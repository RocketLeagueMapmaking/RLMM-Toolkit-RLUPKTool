#include "RLUPKTool.hpp"

#include <QFileInfo>

#include "Decryptor.hpp"
#include "KeyParser.hpp"
#include "PluginManifest.hpp"
#include "PluginSettings.hpp"
#include "RLUPKToolWidget.hpp"

RLUPKTool::RLUPKTool() = default;
RLUPKTool::~RLUPKTool() = default;

// Edit PluginManifest.hpp instead of this
QVariantMap RLUPKTool::manifest() const {
    return {
        { "id", PluginManifest::ID },
        { "title", PluginManifest::TITLE },
        { "author", PluginManifest::AUTHOR },
        { "version", PluginManifest::VERSION },
        { "description", PluginManifest::DESCRIPTION },
        { "website", PluginManifest::WEBSITE },
        { "toolkitVersionMin", PluginManifest::TOOLKIT_VERSION_MIN },
        { "icon", PluginManifest::ICON },
    };
}

QWidget* RLUPKTool::start() {
    mDecryptor = std::make_unique<Decryptor>();
    mWidget = std::make_unique<RLUPKToolWidget>(*mDecryptor);

    // After those of the widget, so that it is up to date if another plugin starts the next run right away
    connect(mDecryptor.get(), &Decryptor::packageFinished, this, [this](int index, const QString& result, Decryptor::Outcome outcome) {
        if (outcome != Decryptor::Outcome::Canceled) {
            onPackageFinished(index, result, outcome == Decryptor::Outcome::Decrypted);
        }
        });
    connect(mDecryptor.get(), &Decryptor::finished, this, [this](int, bool isCanceled) { finishRun(isCanceled); });
    return mWidget.get();
}

void RLUPKTool::stop() {
    mWidget.reset();
    mDecryptor.reset();    // Waits for its threads, but does not report the end of the run
    finishRun(true);
}

// ---------- for other plugins ----------

QString RLUPKTool::decryptionProblem() const {
    if (!mDecryptor) {
        return "RLUPKTool is not running";
    }
    if (mDecryptor->isRunning()) {
        return "RLUPKTool is already decrypting packages";
    }
    const ParsedKeys parsed = parseKeys(settings().value("keys").toString());
    if (parsed.badLine > 0) {
        return QString("Line %1 of the keys in RLUPKTool is not an AES-256 key").arg(parsed.badLine);
    }
    if (parsed.keys.empty()) {
        return "RLUPKTool has no key";
    }
    return {};
}

QString RLUPKTool::decrypt(const QStringList& packages, const QString& outputFolder) {
    const QString problem = decryptionProblem();
    if (!problem.isEmpty()) {
        return problem;
    }
    if (packages.isEmpty()) {
        return "No packages to decrypt";
    }
    const ParsedKeys parsed = parseKeys(settings().value("keys").toString());
    if (!mDecryptor->start(packages, outputFolder, parsed.keys)) {
        return mDecryptor->errorString();
    }

    // The signals of its threads only arrive after this
    mIsRunning = true;
    mPackages = packages;
    mFailures.clear();
    mDecryptedCount = 0;
    mFinishedCount = 0;
    return {};
}

void RLUPKTool::cancelDecryption() {
    if (mIsRunning) {
        mDecryptor->cancel();
    }
}

void RLUPKTool::onPackageFinished(int index, const QString& result, bool isDecrypted) {
    if (!mIsRunning) {
        return;    // The tab's
    }
    if (isDecrypted) {
        ++mDecryptedCount;
    }
    else {
        mFailures.append(QFileInfo(mPackages[index]).fileName() + ": " + result);
    }
    ++mFinishedCount;
    emit decryptionProgress(mFinishedCount, int(mPackages.size()));
}

void RLUPKTool::finishRun(bool isCanceled) {
    if (!mIsRunning) {
        return;
    }
    mIsRunning = false;
    const QStringList failures = mFailures;    // A copy, because decrypt() can be called in response
    emit decryptionFinished(mDecryptedCount, failures, isCanceled);
}
