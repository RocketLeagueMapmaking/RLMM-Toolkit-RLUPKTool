#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <QThread>

#include <memory>
#include <vector>

#include "Aes256.hpp"

// Decrypts packages in the background. It does not use widgets, so it also works without the tab.
//
// Use it on one thread that has an event loop, such as the UI thread. All signals arrive there. The index
// is that of the package in the list given to start().
class Decryptor : public QObject {
    Q_OBJECT
public:
    enum class Outcome { Decrypted, Failed, Canceled };    // Failed includes packages that are not encrypted

    // What decrypted packages end in
    static constexpr char OUTPUT_SUFFIX[] = "_decrypted.upk";

    explicit Decryptor(QObject* parent = nullptr);
    ~Decryptor();    // Cancels, and waits for the threads to end

    // Where start() saves a package
    static QString outputPath(const QString& package, const QString& outputFolder);

    // An estimate in bytes, usually too high
    static qint64 estimateOutputSize(qint64 inputSize, qint64 packageCount);

    // Returns false if it is already running, or if the output folder cannot be created. errorString()
    // has the reason. Otherwise, it emits started(), and finished() follows.
    bool start(const QStringList& packages, const QString& outputFolder, const std::vector<rlupk::AesKey>& keys);
    void cancel();    // Does not wait, finished() still follows
    bool isRunning() const;
    QString errorString() const;

signals:
    void started(int count);
    void packageStarted(int index);
    void packageFinished(int index, const QString& result, Decryptor::Outcome outcome);
    void finished(int decryptedCount, bool isCanceled);

private:
    void decrypt(int firstIndex);
    void onWorkerFinished();
    void waitForWorkers();

    // Not changed while the workers run, because they read them
    QStringList mPackages;
    QString mOutputFolder;
    std::vector<rlupk::AesKey> mKeys;

    QString mErrorString;
    int mDecryptedCount = 0;
    int mCompletedCount = 0;    // Decrypted, skipped or failed
    int mActiveWorkers = 0;
    std::vector<std::unique_ptr<QThread>> mWorkers;
};
