#include "RLUPKToolWidget.hpp"

#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLocale>
#include <QMessageBox>
#include <QSettings>
#include <QSignalBlocker>

#include <initializer_list>
#include <utility>

#include "Decryptor.hpp"
#include "icons.hpp"
#include "KeyParser.hpp"
#include "PackageCategories.hpp"
#include "PluginSettings.hpp"

namespace {

enum Column { PackageColumn, SizeColumn, ResultColumn, ColumnCount };

const int CATEGORIES_ROLE = Qt::UserRole;    // In the package column
const int BYTES_ROLE = Qt::UserRole;         // In the size column
const int CATEGORIES_PER_ROW = 8;

const char* const QUEUED = "Queued";
const char* const CANCELED = "Canceled";

// Where the game has its packages, or an empty string if the toolkit does not know the game's folder
QString defaultPackagesFolder() {
    const QString game = QSettings("RLMM", "RLMMToolkit").value("rocketLeaguePath").toString();
    if (game.isEmpty()) {
        return {};
    }
    const QString packages = QDir(game).filePath("TAGame/CookedPCConsole");
    return QDir(packages).exists() ? packages : game;
}

// A folder that can be typed or browsed for
QHBoxLayout* createFolderRow(QLineEdit& edit, QPushButton& button) {
    auto* icon = new IconLabel("file/folder");
    icon->setToolTip("Folder");

    auto* row = new QHBoxLayout();
    row->addWidget(icon);
    row->addWidget(&edit, 1);
    row->addWidget(&button);
    return row;
}

}

RLUPKToolWidget::RLUPKToolWidget(Decryptor& decryptor, QWidget* parent) :
    QWidget(parent),
    mDecryptor(decryptor)
{
    auto* layout = new QVBoxLayout(this);
    layout->addWidget(createPackagesBox(), 1);
    layout->addWidget(createKeysBox());
    layout->addWidget(createOutputBox());

    connect(&mDecryptor, &Decryptor::started, this, &RLUPKToolWidget::onDecryptionStarted);
    connect(&mDecryptor, &Decryptor::packageStarted, this, [this](int index) {
        if (!mRunning.isEmpty()) {
            mRunning[index]->setText(ResultColumn, "Decrypting...");
        }
        });
    connect(&mDecryptor, &Decryptor::packageFinished, this, &RLUPKToolWidget::onPackageFinished);
    connect(&mDecryptor, &Decryptor::finished, this, &RLUPKToolWidget::onDecryptionFinished);

    listPackages();
}

// ---------- packages ----------

QGroupBox* RLUPKToolWidget::createPackagesBox() {
    mFolderEdit.setPlaceholderText("Rocket League's TAGame\\CookedPCConsole folder");
    mFolderEdit.setText(settings().value("folder").toString());
    mFolderButton.setText("Browse...");
    connect(&mFolderEdit, &QLineEdit::editingFinished, this, [this]() {
        if (mFolderEdit.text() != settings().value("folder").toString()) {
            listPackages();
        }
        });
    connect(&mFolderButton, &QPushButton::clicked, this, [this]() {
        const QString current = mFolderEdit.text().isEmpty() ? defaultPackagesFolder() : mFolderEdit.text();
        const QString folder = QFileDialog::getExistingDirectory(this, "Folder with packages", current);
        if (!folder.isEmpty()) {
            mFolderEdit.setText(QDir::toNativeSeparators(folder));
            listPackages();
        }
        });

    mFilterEdit.setPlaceholderText("Filter by name");
    mFilterEdit.setClearButtonEnabled(true);
    mCheckButton.setText("Check all");
    mCheckButton.setToolTip("Checks the packages that are shown");
    mUncheckButton.setText("Uncheck all");
    mUncheckButton.setToolTip("Unchecks the packages that are shown");
    connect(&mFilterEdit, &QLineEdit::textChanged, this, &RLUPKToolWidget::applyFilter);
    connect(&mCheckButton, &QPushButton::clicked, this, [this]() { setAllChecked(true); });
    connect(&mUncheckButton, &QPushButton::clicked, this, [this]() { setAllChecked(false); });

    mPackages.setHeaderLabels({ "Package", "Size", "Result" });
    mPackages.setRootIsDecorated(false);
    mPackages.setUniformRowHeights(true);
    mPackages.setColumnWidth(PackageColumn, 320);
    mPackages.setColumnWidth(SizeColumn, 100);
    connect(&mPackages, &QTreeWidget::itemChanged, this, [this](QTreeWidgetItem*, int column) {
        if (column == PackageColumn) {
            updateState();
        }
        });

    auto* filter = new QHBoxLayout();
    filter->addWidget(&mFilterEdit, 1);
    filter->addWidget(&mCheckButton);
    filter->addWidget(&mUncheckButton);

    auto* box = new QGroupBox("Packages");
    auto* layout = new QVBoxLayout(box);
    layout->addLayout(createFolderRow(mFolderEdit, mFolderButton));
    layout->addLayout(filter);
    layout->addLayout(createCategoryButtons());
    layout->addWidget(&mPackages, 1);
    return box;
}

// Any number of them can be on. Without any, all categories are shown.
QVBoxLayout* RLUPKToolWidget::createCategoryButtons() {
    auto* rows = new QVBoxLayout();
    rows->setSpacing(0);
    QHBoxLayout* row = nullptr;
    for (const PackageCategory& category : packageCategories()) {
        if (mCategoryButtons.size() % CATEGORIES_PER_ROW == 0) {
            row = new QHBoxLayout();
            row->setSpacing(0);
            row->setAlignment(Qt::AlignLeft);
            rows->addLayout(row);
        }
        auto* button = new QPushButton(toolkitIcon(category.icon), category.name);
        button->setCheckable(true);
        connect(button, &QPushButton::toggled, this, [this, button](bool on) {
            button->setDefault(on);    // The toolkit makes these green
            applyFilter();
            });
        row->addWidget(button);
        mCategoryButtons.append(button);
    }
    return rows;
}

void RLUPKToolWidget::listPackages() {
    const QString folder = mFolderEdit.text();
    settings().setValue("folder", folder);

    QList<QTreeWidgetItem*> items;
    // An empty path would be the current folder
    const QFileInfoList files = folder.isEmpty() ? QFileInfoList() : QDir(folder).entryInfoList({ "*.upk" }, QDir::Files, QDir::Name);
    for (const QFileInfo& file : files) {
        // The shader cache is not a normal package
        if (file.fileName().endsWith(Decryptor::OUTPUT_SUFFIX) || file.fileName().contains("RefShaderCache")) {
            continue;
        }
        auto* item = new QTreeWidgetItem({ file.fileName(), QLocale().formattedDataSize(file.size()) });
        item->setCheckState(PackageColumn, Qt::Unchecked);
        item->setData(PackageColumn, CATEGORIES_ROLE, categoriesOf(file.completeBaseName()));
        item->setData(SizeColumn, BYTES_ROLE, file.size());
        item->setTextAlignment(SizeColumn, Qt::AlignRight | Qt::AlignVCenter);
        items.append(item);
    }

    {
        const QSignalBlocker blocker(mPackages);
        mPackages.clear();
        mPackages.addTopLevelItems(items);
    }
    mSummary.clear();
    applyFilter();
    updateState();
}

void RLUPKToolWidget::applyFilter() {
    quint32 categories = 0;
    for (int i = 0; i < mCategoryButtons.size(); ++i) {
        if (mCategoryButtons[i]->isChecked()) {
            categories |= 1u << i;
        }
    }

    for (int i = 0; i < mPackages.topLevelItemCount(); ++i) {
        QTreeWidgetItem* item = mPackages.topLevelItem(i);
        const bool nameMatches = item->text(PackageColumn).contains(mFilterEdit.text(), Qt::CaseInsensitive);
        const bool categoryMatches = categories == 0 || (item->data(PackageColumn, CATEGORIES_ROLE).toUInt() & categories);
        item->setHidden(!nameMatches || !categoryMatches);
    }
}

void RLUPKToolWidget::setAllChecked(bool checked) {
    {
        // Otherwise, the state would be updated after every package
        const QSignalBlocker blocker(mPackages);
        for (int i = 0; i < mPackages.topLevelItemCount(); ++i) {
            QTreeWidgetItem* item = mPackages.topLevelItem(i);
            if (!item->isHidden()) {
                item->setCheckState(PackageColumn, checked ? Qt::Checked : Qt::Unchecked);
            }
        }
    }
    mPackages.viewport()->update();
    updateState();
}

QList<QTreeWidgetItem*> RLUPKToolWidget::checkedPackages() const {
    QList<QTreeWidgetItem*> items;
    for (int i = 0; i < mPackages.topLevelItemCount(); ++i) {
        QTreeWidgetItem* item = mPackages.topLevelItem(i);
        if (item->checkState(PackageColumn) == Qt::Checked) {
            items.append(item);
        }
    }
    return items;
}

// ---------- keys ----------

QGroupBox* RLUPKToolWidget::createKeysBox() {
    mKeysEdit.setPlaceholderText("One AES-256 key per line, as Base64, hex or 0x00, 0x01, ...");
    mKeysEdit.setLineWrapMode(QPlainTextEdit::NoWrap);
    mKeysEdit.setTabChangesFocus(true);
    mKeysEdit.setFixedHeight(4 * mKeysEdit.fontMetrics().lineSpacing());
    mKeysEdit.setPlainText(settings().value("keys").toString());
    mLoadKeysButton.setText("Load keys.txt...");
    connect(&mKeysEdit, &QPlainTextEdit::textChanged, this, [this]() {
        settings().setValue("keys", mKeysEdit.toPlainText());
        updateState();
        });
    connect(&mLoadKeysButton, &QPushButton::clicked, this, &RLUPKToolWidget::onLoadKeysClicked);

    auto* box = new QGroupBox("Keys");
    auto* layout = new QHBoxLayout(box);
    layout->addWidget(&mKeysEdit, 1);
    layout->addWidget(&mLoadKeysButton, 0, Qt::AlignTop);
    return box;
}

void RLUPKToolWidget::onLoadKeysClicked() {
    const QString path = QFileDialog::getOpenFileName(this, "Load keys", {}, "Text files (*.txt);;All files (*)");
    if (path.isEmpty()) {
        return;    // Canceled
    }
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "Load keys", file.errorString());
        return;
    }
    mKeysEdit.setPlainText(QString::fromUtf8(file.readAll()).trimmed());
}

// ---------- output ----------

QGroupBox* RLUPKToolWidget::createOutputBox() {
    mOutputEdit.setPlaceholderText("Where to save the decrypted packages");
    mOutputEdit.setText(settings().value("output").toString());
    mOutputButton.setText("Browse...");
    connect(&mOutputEdit, &QLineEdit::textChanged, this, [this]() {
        settings().setValue("output", mOutputEdit.text());
        updateState();
        });
    connect(&mOutputButton, &QPushButton::clicked, this, [this]() {
        const QString folder = QFileDialog::getExistingDirectory(this, "Folder for decrypted packages", mOutputEdit.text());
        if (!folder.isEmpty()) {
            mOutputEdit.setText(QDir::toNativeSeparators(folder));
        }
        });

    mDecryptButton.setText("Decrypt");
    mDecryptButton.setDefault(true);
    mCancelButton.setText("Cancel");
    mProgress.setFormat("%v / %m");
    connect(&mDecryptButton, &QPushButton::clicked, this, &RLUPKToolWidget::onDecryptClicked);
    connect(&mCancelButton, &QPushButton::clicked, this, [this]() {
        mDecryptor.cancel();
        mCancelButton.setEnabled(false);
        });

    auto* work = new QHBoxLayout();
    work->addWidget(&mDecryptButton);
    work->addWidget(&mCancelButton);
    work->addWidget(&mProgress, 1);

    mEstimate.setToolTip("Usually too high, to be on the safe side");
    auto* state = new QHBoxLayout();
    state->addWidget(&mStatus, 1);
    state->addWidget(&mEstimate);

    auto* box = new QGroupBox("Output");
    auto* layout = new QVBoxLayout(box);
    layout->addLayout(createFolderRow(mOutputEdit, mOutputButton));
    layout->addLayout(work);
    layout->addLayout(state);
    return box;
}

void RLUPKToolWidget::onDecryptClicked() {
    const QDir folder(mFolderEdit.text());
    mRunning = checkedPackages();
    QStringList packages;
    for (const QTreeWidgetItem* item : mRunning) {
        packages.append(folder.filePath(item->text(PackageColumn)));
    }
    if (!mDecryptor.start(packages, mOutputEdit.text(), parseKeys(mKeysEdit.toPlainText()).keys)) {
        mSummary = mDecryptor.errorString();
        mRunning.clear();
        updateState();
    }
}

void RLUPKToolWidget::onDecryptionStarted(int count) {
    for (QTreeWidgetItem* item : mRunning) {
        item->setText(ResultColumn, QUEUED);
    }
    mProgress.setRange(0, count);
    mProgress.setValue(0);
    updateState();
}

void RLUPKToolWidget::onPackageFinished(int index, const QString& result) {
    if (!mRunning.isEmpty()) {
        mRunning[index]->setText(ResultColumn, result);
    }
    mProgress.setValue(mProgress.value() + 1);
}

void RLUPKToolWidget::onDecryptionFinished(int decryptedCount) {
    for (QTreeWidgetItem* item : mRunning) {
        if (item->text(ResultColumn) == QUEUED) {
            item->setText(ResultColumn, CANCELED);
        }
    }
    mSummary = QString("Decrypted %1 of %2 packages").arg(decryptedCount).arg(mProgress.maximum());
    if (mRunning.isEmpty()) {
        mSummary += " for another plugin";
    }
    mRunning.clear();
    updateState();
}

// ---------- state ----------

// Enables what can be used, and says what is missing.
void RLUPKToolWidget::updateState() {
    const bool running = mDecryptor.isRunning();
    for (QWidget* widget : std::initializer_list<QWidget*>{ &mFolderEdit, &mFolderButton, &mCheckButton,
        &mUncheckButton, &mKeysEdit, &mLoadKeysButton, &mOutputEdit, &mOutputButton }) {
        widget->setEnabled(!running);
    }
    mCancelButton.setEnabled(running);
    if (running) {
        mDecryptButton.setEnabled(false);
        mStatus.setText(mRunning.isEmpty() ? "Decrypting for another plugin..." : "Decrypting...");
        return;
    }

    const QList<QTreeWidgetItem*> packages = checkedPackages();
    const int count = int(packages.size());
    qint64 inputSize = 0;
    for (const QTreeWidgetItem* item : packages) {
        inputSize += item->data(SizeColumn, BYTES_ROLE).toLongLong();
    }
    mEstimate.setText(count > 0 ? "Estimated output size: " + QLocale().formattedDataSize(Decryptor::estimateOutputSize(inputSize, count), 1) : QString());

    const ParsedKeys parsed = parseKeys(mKeysEdit.toPlainText());
    QString missing;
    if (mPackages.topLevelItemCount() == 0) {
        missing = "Choose a folder with packages";
    }
    else if (count == 0) {
        missing = "Check the packages to decrypt";
    }
    else if (parsed.badLine > 0) {
        missing = QString("Line %1 of the keys is not an AES-256 key").arg(parsed.badLine);
    }
    else if (parsed.keys.empty()) {
        missing = "Enter a key";
    }
    else if (mOutputEdit.text().isEmpty()) {
        missing = "Choose an output folder";
    }

    mDecryptButton.setText(count > 0 ? QString("Decrypt (%1)").arg(count) : QString("Decrypt"));
    mDecryptButton.setEnabled(missing.isEmpty());
    mStatus.setText(missing.isEmpty() ? mSummary : missing);
}
