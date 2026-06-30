#include "AccountDialog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QScrollArea>
#include <QToolButton>
#include <QApplication>
#include <QStyle>
#include <QDialogButtonBox>
#include <QMessageBox>
#include <QUuid>
#include <QDebug>

AccountDialog::AccountDialog(QWidget *parent) : QDialog(parent) {
    setWindowTitle("Register Account");
    setMinimumSize(780, 560);
    setupUI();
}

void AccountDialog::setupUI() {
    setStyleSheet(R"(
        QDialog { background: #1e1e1e; color: #ddd; }
        QGroupBox { border: 1px solid #444; border-radius: 4px; margin-top: 8px; color: #bbb; padding: 8px; }
        QGroupBox::title { subcontrol-origin: margin; subcontrol-position: top left; padding: 0 4px; }
        QLineEdit, QComboBox { background: #2a2a2a; border: 1px solid #555; color: #eee; padding: 4px; border-radius: 3px; }
        QLabel { color: #ccc; }
        QPushButton { background: #2d2d2d; color: #ccc; border: 1px solid #555; border-radius: 4px; padding: 5px 14px; }
        QPushButton:hover { background: #3d3d3d; }
        QTabBar::tab { background: #2d2d2d; color: #aaa; border: 1px solid #555; border-bottom: none; padding: 5px 14px; border-radius: 3px 3px 0 0; margin-right: 2px; }
        QTabBar::tab:selected { background: #3d3d3d; color: #fff; }
        QScrollArea { border: none; background: transparent; }
    )");

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(10);

    // Title
    auto *titleLabel = new QLabel("Choose a cloud service to connect:", this);
    titleLabel->setStyleSheet("font-size: 14px; color: #bbb; padding: 4px 0;");
    mainLayout->addWidget(titleLabel);

    // Category tabs
    m_categoryTabs = new QTabBar(this);
    m_categoryTabs->addTab("All");
    m_categoryTabs->addTab("Personal");
    m_categoryTabs->addTab("Business");
    m_categoryTabs->addTab("NAS");
    mainLayout->addWidget(m_categoryTabs);

    // Type grid scroll area
    auto *scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFixedHeight(280);
    scroll->setStyleSheet("background: #181818; border: 1px solid #333;");

    m_typeGrid = new QWidget;
    m_typeGrid->setStyleSheet("background: #181818;");
    scroll->setWidget(m_typeGrid);
    mainLayout->addWidget(scroll);

    // Account details
    auto *detailGroup = new QGroupBox("Account Details", this);
    auto *detailForm = new QFormLayout(detailGroup);

    m_nameEdit = new QLineEdit(detailGroup);
    m_nameEdit->setPlaceholderText("My Google Drive");
    detailForm->addRow("Display Name:", m_nameEdit);

    m_remoteNameEdit = new QLineEdit(detailGroup);
    m_remoteNameEdit->setPlaceholderText("gdrive1  (used in rclone config, no spaces)");
    detailForm->addRow("Remote Name:", m_remoteNameEdit);

    // Dynamic params area
    m_paramWidget = new QWidget(detailGroup);
    m_paramForm = new QFormLayout(m_paramWidget);
    m_paramForm->setContentsMargins(0,0,0,0);
    detailForm->addRow(m_paramWidget);

    mainLayout->addWidget(detailGroup);

    // Description label
    m_descLabel = new QLabel("Select a cloud type above.", this);
    m_descLabel->setStyleSheet("color: #888; font-size: 11px; font-style: italic;");
    m_descLabel->setWordWrap(true);
    mainLayout->addWidget(m_descLabel);

    // Buttons
    auto *btnRow = new QHBoxLayout;
    auto *okBtn = new QPushButton("Add Account", this);
    okBtn->setStyleSheet("QPushButton { background: #1a4c1a; color: #fff; border: 1px solid #2a6a2a; padding: 6px 20px; } QPushButton:hover { background: #226622; }");
    auto *cancelBtn = new QPushButton("Cancel", this);
    cancelBtn->setStyleSheet("QPushButton { padding: 6px 20px; }");
    btnRow->addStretch();
    btnRow->addWidget(okBtn);
    btnRow->addWidget(cancelBtn);
    mainLayout->addLayout(btnRow);

    connect(m_categoryTabs, &QTabBar::currentChanged, this, &AccountDialog::onCategoryChanged);
    connect(okBtn, &QPushButton::clicked, this, &AccountDialog::onAccept);
    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);

    // Initial population
    buildTypeGrid("All");
}

void AccountDialog::buildTypeGrid(const QString &category) {
    // Clear existing
    delete m_typeGrid->layout();
    QLayoutItem *child;
    while ((child = m_typeGrid->layout()) != nullptr) {}
    for (auto *c : m_typeGrid->children()) {
        if (auto *w = qobject_cast<QWidget*>(c)) w->deleteLater();
    }

    auto *grid = new QGridLayout(m_typeGrid);
    grid->setSpacing(8);
    grid->setContentsMargins(10, 10, 10, 10);

    auto types = AccountManager::knownTypes();
    m_filteredTypes.clear();

    for (const auto &t : types) {
        if (category == "All" || t.category == category)
            m_filteredTypes.append(t);
    }

    int col = 0, row = 0;
    const int cols = 7;

    for (const auto &t : m_filteredTypes) {
        auto *btn = new QToolButton(m_typeGrid);
        btn->setText(t.displayName);
        btn->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
        btn->setIcon(QIcon::fromTheme(t.iconName, QIcon::fromTheme("folder-cloud",
            QApplication::style()->standardIcon(QStyle::SP_DirIcon))));
        btn->setIconSize(QSize(32, 32));
        btn->setFixedSize(90, 72);
        btn->setCheckable(true);
        btn->setAutoExclusive(true);
        btn->setProperty("cloudType", t.id);
        btn->setStyleSheet(R"(
            QToolButton {
                background: transparent;
                color: #ccc;
                border: 2px solid transparent;
                border-radius: 6px;
                font-size: 10px;
                padding: 4px;
            }
            QToolButton:hover { background: #2a3a4a; border-color: #445; }
            QToolButton:checked { background: #1a3a5a; border-color: #2d7dd2; color: #fff; }
        )");

        connect(btn, &QToolButton::clicked, this, [this, t]() {
            m_selectedType = t.id;
            m_descLabel->setText(QString("Selected: %1 (rclone type: %2)").arg(t.displayName).arg(t.id));

            // Auto-fill remote name
            if (m_remoteNameEdit->text().isEmpty()) {
                m_remoteNameEdit->setText(t.id + "1");
            }
            if (m_nameEdit->text().isEmpty()) {
                m_nameEdit->setText("My " + t.displayName);
            }

            // Build dynamic param fields
            // Remove old fields
            m_paramEdits.clear();
            QLayoutItem *item;
            while ((item = m_paramForm->takeAt(0)) != nullptr) {
                if (item->widget()) item->widget()->deleteLater();
                delete item;
            }

            // Add type-specific fields
            auto addField = [&](const QString &label, const QString &key, const QString &placeholder = QString(), bool password = false) {
                auto *edit = new QLineEdit(m_paramWidget);
                edit->setPlaceholderText(placeholder);
                if (password) edit->setEchoMode(QLineEdit::Password);
                m_paramEdits[key] = edit;
                m_paramForm->addRow(label + ":", edit);
            };

            if (t.id == "sftp" || t.id == "ftp") {
                addField("Host", "host", "hostname or IP");
                addField("User", "user", "username");
                addField("Password", "pass", "password", true);
                if (t.id == "sftp") addField("Key File", "key_file", "/path/to/private/key");
            } else if (t.id == "s3" || t.id == "wasabi") {
                addField("Access Key ID", "access_key_id", "AWS access key");
                addField("Secret Key", "secret_access_key", "AWS secret key", true);
                addField("Region", "region", "us-east-1");
            } else if (t.id == "webdav") {
                addField("URL", "url", "https://yourserver/dav");
                addField("User", "user", "username");
                addField("Password", "pass", "password", true);
            } else if (t.id == "smb") {
                addField("Host", "host", "hostname or IP");
                addField("User", "user", "domain\\username");
                addField("Password", "pass", "password", true);
            }
            // For OAuth types (Google Drive, OneDrive, Dropbox, etc.)
            // rclone handles OAuth interactively; we just need the remote name
        });

        grid->addWidget(btn, row, col);
        if (++col >= cols) { col = 0; row++; }
    }
    // Fill remaining cells
    grid->setColumnStretch(cols, 1);
}

void AccountDialog::onCategoryChanged(int idx) {
    QStringList cats = {"All", "Personal", "Business", "NAS"};
    if (idx >= 0 && idx < cats.size())
        buildTypeGrid(cats[idx]);
}

void AccountDialog::onTypeSelected(QListWidgetItem *) {}

void AccountDialog::onAccept() {
    if (m_selectedType.isEmpty()) {
        QMessageBox::warning(this, "No type selected", "Please select a cloud service type.");
        return;
    }
    if (m_nameEdit->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "Name required", "Please enter a display name.");
        return;
    }
    if (m_remoteNameEdit->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "Remote name required", "Please enter a remote name (no spaces).");
        return;
    }

    m_result.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    m_result.name = m_nameEdit->text().trimmed();
    m_result.type = m_selectedType;
    m_result.remoteName = m_remoteNameEdit->text().trimmed().replace(' ', '_');

    for (auto it = m_paramEdits.begin(); it != m_paramEdits.end(); ++it) {
        if (!it.value()->text().isEmpty())
            m_result.params[it.key()] = it.value()->text();
    }

    accept();
}
