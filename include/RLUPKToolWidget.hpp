#pragma once

#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QTreeWidget>
#include <QVBoxLayout>
#include <QWidget>

class Decryptor;

// The content of the plugin's tab: choose packages, enter keys, and decrypt. Decryptor does the work. Other
// plugins can use the same one, so what it reports is not always about the packages in the tab.
class RLUPKToolWidget : public QWidget {
    Q_OBJECT
public:
    explicit RLUPKToolWidget(Decryptor& decryptor, QWidget* parent = nullptr);

private:
    QGroupBox* createPackagesBox();
    QGroupBox* createKeysBox();
    QGroupBox* createOutputBox();

    QVBoxLayout* createCategoryButtons();

    void listPackages();
    void applyFilter();
    void setAllChecked(bool checked);
    QList<QTreeWidgetItem*> checkedPackages() const;

    void onLoadKeysClicked();
    void onDecryptClicked();
    void onDecryptionStarted(int count);
    void onPackageFinished(int index, const QString& result);
    void onDecryptionFinished(int decryptedCount);

    void updateState();

    // Packages
    QLineEdit mFolderEdit;
    QPushButton mFolderButton;
    QLineEdit mFilterEdit;
    QPushButton mCheckButton;
    QPushButton mUncheckButton;
    QList<QPushButton*> mCategoryButtons;
    QTreeWidget mPackages;

    // Keys
    QPlainTextEdit mKeysEdit;
    QPushButton mLoadKeysButton;

    // Output
    QLineEdit mOutputEdit;
    QPushButton mOutputButton;
    QPushButton mDecryptButton;
    QPushButton mCancelButton;
    QProgressBar mProgress;
    QLabel mStatus;
    QLabel mEstimate;

    Decryptor& mDecryptor;
    QList<QTreeWidgetItem*> mRunning;    // The packages given to mDecryptor, in the same order. Empty for other plugins
    QString mSummary;                    // What came out of the last run
};
