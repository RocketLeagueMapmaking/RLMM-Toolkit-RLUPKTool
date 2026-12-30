#include "Decryptor.hpp"

#include <QDir>
#include <QFileInfo>
#include <QLoggingCategory>

#include <exception>

#include "PluginManifest.hpp"
#include "UpkPackage.hpp"

namespace {

// What is logged with this is in the toolkit's log (File > View Log)
Q_LOGGING_CATEGORY(pluginLog, PluginManifest::ID)

const int WORKER_COUNT = 4;

QString describe(rlupk::DecryptResult result) {
    switch (result) {
    case rlupk::DecryptResult::Decrypted:
        return "Decrypted";
    case rlupk::DecryptResult::NotEncrypted:
        return "Not encrypted, skipped";
    case rlupk::DecryptResult::NoMatchingKey:
        return "No matching key";
    case rlupk::DecryptResult::Canceled:
        return "Canceled";
    }
    return {};
}

}

Decryptor::Decryptor(QObject* parent) :
    QObject(parent)
{
}

Decryptor::~Decryptor() {
    cancel();
    waitForWorkers();
}

QString Decryptor::outputPath(const QString& package, const QString& outputFolder) {
    return QDir(outputFolder).filePath(QFileInfo(package).completeBaseName() + OUTPUT_SUFFIX);
}

// Decrypting also decompresses, by how much is only known afterwards. This is based on 18,000 packages
// of December 2026, which grew from 8.5 to 28.4 GB. It is a bit too high for each category, and by
// about a quarter for all together. A single package can still get much larger.
qint64 Decryptor::estimateOutputSize(qint64 inputSize, qint64 packageCount) {
    return 3 * inputSize + 640 * 1024 * packageCount;
}

bool Decryptor::start(const QStringList& packages, const QString& outputFolder, const std::vector<rlupk::AesKey>& keys) {
    if (isRunning()) {
        mErrorString = "Decryption is already running";
        return false;
    }
    if (!QDir(outputFolder).mkpath(".")) {
        mErrorString = "The output folder could not be created";
        qCCritical(pluginLog).noquote() << mErrorString + ":" << QDir::toNativeSeparators(outputFolder);
        return false;
    }
    waitForWorkers();    // Those of the last run

    mPackages = packages;
    mOutputFolder = outputFolder;
    mKeys = keys;
    mErrorString.clear();
    mDecryptedCount = 0;
    mCompletedCount = 0;
    qCInfo(pluginLog) << "Decrypting" << mPackages.size() << "packages";

    mActiveWorkers = WORKER_COUNT;
    for (int i = 0; i < WORKER_COUNT; ++i) {
        mWorkers.emplace_back(QThread::create([this, i]() { decrypt(i); }));
        connect(mWorkers.back().get(), &QThread::finished, this, &Decryptor::onWorkerFinished);
        mWorkers.back()->start();
    }
    emit started(int(mPackages.size()));
    return true;
}

void Decryptor::cancel() {
    for (const auto& worker : mWorkers) {
        worker->requestInterruption();
    }
}

bool Decryptor::isRunning() const {
    return mActiveWorkers > 0;
}

QString Decryptor::errorString() const {
    return mErrorString;
}

// Runs in a worker. Everything that is not for the workers goes back to the thread of this object.
void Decryptor::decrypt(int firstIndex) {
    const auto isCanceled = []() { return QThread::currentThread()->isInterruptionRequested(); };
    const QStringList& packages = mPackages;    // Const, because otherwise each access could copy the list

    // The workers take turns, because packages of the same kind are next to each other
    for (int i = firstIndex; i < packages.size() && !isCanceled(); i += WORKER_COUNT) {
        QMetaObject::invokeMethod(this, [this, i]() { emit packageStarted(i); }, Qt::QueuedConnection);

        rlupk::DecryptResult result = rlupk::DecryptResult::NoMatchingKey;
        QString text;
        try {
            result = rlupk::decryptFile(QFileInfo(packages[i]).filesystemFilePath(),
                QFileInfo(outputPath(packages[i], mOutputFolder)).filesystemFilePath(), mKeys, isCanceled);
            text = describe(result);
        }
        catch (const std::exception& e) {
            text = QString::fromLocal8Bit(e.what());
        }

        const Outcome outcome = result == rlupk::DecryptResult::Decrypted ? Outcome::Decrypted
            : result == rlupk::DecryptResult::Canceled ? Outcome::Canceled : Outcome::Failed;
        if (outcome == Outcome::Failed) {
            qCWarning(pluginLog).noquote() << QFileInfo(packages[i]).fileName() + ":" << text;
        }
        QMetaObject::invokeMethod(this, [this, i, outcome, text]() {
            mDecryptedCount += outcome == Outcome::Decrypted ? 1 : 0;
            mCompletedCount += outcome != Outcome::Canceled ? 1 : 0;
            emit packageFinished(i, text, outcome);
            }, Qt::QueuedConnection);
    }
}

void Decryptor::onWorkerFinished() {
    if (--mActiveWorkers > 0) {
        return;
    }
    const bool isCanceled = mCompletedCount < mPackages.size();
    qCInfo(pluginLog).noquote() << QString("Decryption %1, %2 of %3 packages successfully decrypted")
        .arg(isCanceled ? "canceled" : "complete").arg(mDecryptedCount).arg(mPackages.size());
    emit finished(mDecryptedCount, isCanceled);
}

void Decryptor::waitForWorkers() {
    for (const auto& worker : mWorkers) {
        worker->wait();
    }
    mWorkers.clear();
}
