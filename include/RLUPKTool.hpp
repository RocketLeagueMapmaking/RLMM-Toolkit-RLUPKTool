#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantMap>

#include <memory>

#include "RLMMInterface.hpp"

class Decryptor;
class RLUPKToolWidget;

// What RLMM Toolkit loads. RLMMInterface.hpp explains when it calls what.
//
// Other plugins can use decrypt(), cancelDecryption() and the signals, on the UI thread. They only know this
// as a QObject, and find these by name. So do not rename them, and do not change their parameters.
class RLUPKTool : public QObject, public RLMMInterface {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID RLMMInterface_iid)
    Q_INTERFACES(RLMMInterface)

public:
    RLUPKTool();
    ~RLUPKTool();

    QVariantMap manifest() const override;
    QWidget* start() override;
    void stop() override;

    // Decrypts packages in the background, with the keys entered in the tab. Example.upk becomes
    // Example_decrypted.upk in the output folder. Returns why it cannot start, or an empty string. In that
    // case, decryptionFinished() follows. There is only one run at a time, including that of the tab.
    Q_INVOKABLE QString decrypt(const QStringList& packages, const QString& outputFolder);

    // Why decrypt() cannot be used at the moment, or an empty string. So other plugins can tell users before they start
    // something that decrypts later.
    Q_INVOKABLE QString decryptionProblem() const;

    // Does not wait, decryptionFinished() still follows. Does not cancel what the tab decrypts.
    Q_INVOKABLE void cancelDecryption();

signals:
    // Only for decrypt(), not for the tab
    void decryptionProgress(int finishedCount, int count);

    // The failures have the name of the package and the reason
    void decryptionFinished(int decryptedCount, const QStringList& failures, bool isCanceled);

private:
    void onPackageFinished(int index, const QString& result, bool isDecrypted);
    void finishRun(bool isCanceled);

    // These only exist between start() and stop(). The widget uses the decryptor.
    std::unique_ptr<Decryptor> mDecryptor;
    std::unique_ptr<RLUPKToolWidget> mWidget;

    // The run that decrypt() started
    bool mIsRunning = false;
    QStringList mPackages;
    QStringList mFailures;
    int mDecryptedCount = 0;
    int mFinishedCount = 0;
};
