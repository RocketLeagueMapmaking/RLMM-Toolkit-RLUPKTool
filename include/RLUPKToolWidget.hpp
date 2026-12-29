#pragma once

#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QThread>
#include <QTreeWidget>
#include <QVBoxLayout>
#include <QWidget>

#include <memory>
#include <vector>

// The content of the plugin's tab: choose packages, enter keys, and decrypt in the background.
class RLUPKToolWidget : public QWidget {
    Q_OBJECT
public:
    explicit RLUPKToolWidget(QWidget* parent = nullptr);
    ~RLUPKToolWidget();

signals:
    // From the workers. The index is that of the package in mRunning.
    void packageStarted(int index);
    void packageFinished(int index, bool decrypted, const QString& result);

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
    void onPackageFinished(int index, bool decrypted, const QString& result);
    void onWorkerFinished();
    void stopWorkers();

    void updateState();
    bool isRunning() const;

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

    // Work in the background
    QList<QTreeWidgetItem*> mRunning;    // Empty when nothing runs
    QString mSummary;                    // What came out of the last run
    int mDecryptedCount = 0;
    int mFinishedCount = 0;
    int mActiveWorkers = 0;
    std::vector<std::unique_ptr<QThread>> mWorkers;
};
