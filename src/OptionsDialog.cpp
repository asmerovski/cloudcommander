#include "OptionsDialog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QScrollArea>
#include <QPushButton>
#include <QFileDialog>
#include <QSettings>
#include <QApplication>
#include <QStyle>
#include <QStandardPaths>

static const QString darkStyle = R"(
    QDialog { background: #1e1e1e; color: #ddd; }
    QGroupBox { border: 1px solid #444; border-radius: 4px; margin-top: 10px; color: #bbb; padding: 10px 10px 6px 10px; }
    QGroupBox::title { subcontrol-origin: margin; subcontrol-position: top left; padding: 0 4px; }
    QLineEdit, QComboBox, QSpinBox { background: #2a2a2a; border: 1px solid #555; color: #eee; padding: 3px 5px; border-radius: 3px; min-height: 20px; }
    QCheckBox { color: #ccc; spacing: 6px; }
    QLabel { color: #ccc; }
    QPushButton { background: #2d2d2d; color: #ccc; border: 1px solid #555; border-radius: 4px; padding: 5px 14px; }
    QPushButton:hover { background: #3d3d3d; }
    QListWidget { background: #161616; color: #ccc; border: 1px solid #333; font-size: 12px; }
    QListWidget::item { padding: 6px 10px; }
    QListWidget::item:selected { background: #2d5a8e; color: #fff; }
    QListWidget::item:hover { background: #2a3a4a; }
    QStackedWidget { background: #1e1e1e; }
    QScrollArea { border: none; background: transparent; }
)";

OptionsDialog::OptionsDialog(QWidget *parent) : QDialog(parent) {
    setWindowTitle("Options");
    setMinimumSize(680, 560);
    setupUI();
    loadSettings();
}

void OptionsDialog::setupUI() {
    setStyleSheet(darkStyle);

    auto *mainLayout = new QHBoxLayout(this);
    mainLayout->setSpacing(0);
    mainLayout->setContentsMargins(0, 0, 0, 0);

    // Left nav
    m_pageList = new QListWidget(this);
    m_pageList->setFixedWidth(130);
    m_pageList->setFrameShape(QFrame::NoFrame);
    auto addPageItem = [&](const QString &iconName, QStyle::StandardPixmap fallback, const QString &text) {
        QIcon ic = QIcon::fromTheme(iconName, style()->standardIcon(fallback));
        auto *item = new QListWidgetItem(ic, text, m_pageList);
        Q_UNUSED(item);
    };
    addPageItem("preferences-system",    QStyle::SP_ComputerIcon,          "General");
    addPageItem("document-open-recent",  QStyle::SP_FileIcon,              "Logs");
    addPageItem("network-proxy",         QStyle::SP_DriveNetIcon,          "Proxy");
    addPageItem("mail-message",          QStyle::SP_MessageBoxInformation, "eMail");
    m_pageList->setCurrentRow(0);

    mainLayout->addWidget(m_pageList);

    // Right content
    auto *rightWidget = new QWidget(this);
    auto *rightLayout = new QVBoxLayout(rightWidget);
    rightLayout->setContentsMargins(12, 12, 12, 12);
    rightLayout->setSpacing(8);

    m_pages = new QStackedWidget(rightWidget);
    setupGeneralPage();
    setupLogsPage();
    setupProxyPage();
    setupEmailPage();
    rightLayout->addWidget(m_pages, 1);

    // Buttons
    auto *btnRow = new QHBoxLayout;
    auto *okBtn = new QPushButton("OK", rightWidget);
    okBtn->setStyleSheet("QPushButton { background: #1a4c1a; color: #fff; border: 1px solid #2a6a2a; padding: 6px 20px; } QPushButton:hover { background: #226622; }");
    auto *cancelBtn = new QPushButton("Cancel", rightWidget);
    cancelBtn->setStyleSheet("QPushButton { padding: 6px 20px; }");
    btnRow->addStretch();
    btnRow->addWidget(okBtn);
    btnRow->addWidget(cancelBtn);
    rightLayout->addLayout(btnRow);

    mainLayout->addWidget(rightWidget, 1);

    connect(m_pageList, &QListWidget::currentRowChanged, this, &OptionsDialog::onPageChanged);
    connect(okBtn, &QPushButton::clicked, this, &OptionsDialog::onAccept);
    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);
}

void OptionsDialog::setupGeneralPage() {
    auto *page = new QScrollArea;
    page->setWidgetResizable(true);
    auto *w = new QWidget;
    auto *layout = new QVBoxLayout(w);
    layout->setSpacing(10);

    // Language / Theme
    auto *appGroup = new QGroupBox("Application", w);
    auto *appForm = new QFormLayout(appGroup);
    m_langCombo = new QComboBox(appGroup);
    m_langCombo->addItems({"English (United States)", "German", "French", "Spanish", "Italian"});
    appForm->addRow("Language:", m_langCombo);
    auto *getLangBtn = new QPushButton("Get More Languages", appGroup);
    getLangBtn->setStyleSheet("QPushButton { color: #6af; background: transparent; border: none; text-decoration: underline; padding: 0; }");
    appForm->addRow("", getLangBtn);
    m_themeCombo = new QComboBox(appGroup);
    m_themeCombo->addItems({"Auto", "Dark", "Light"});
    appForm->addRow("Theme:", m_themeCombo);
    layout->addWidget(appGroup);

    // Transfer
    auto *xferGroup = new QGroupBox("Transfers", w);
    auto *xferForm = new QFormLayout(xferGroup);
    m_uploadsSpin = new QSpinBox(xferGroup);
    m_uploadsSpin->setRange(1, 10);
    m_uploadsSpin->setValue(2);
    m_uploadsSpin->setFixedWidth(60);
    m_downloadsSpin = new QSpinBox(xferGroup);
    m_downloadsSpin->setRange(1, 10);
    m_downloadsSpin->setValue(2);
    m_downloadsSpin->setFixedWidth(60);
    auto *xferRow = new QHBoxLayout;
    xferRow->addWidget(new QLabel("Simultaneous uploads:"));
    xferRow->addWidget(m_uploadsSpin);
    xferRow->addSpacing(20);
    xferRow->addWidget(new QLabel("Simultaneous downloads:"));
    xferRow->addWidget(m_downloadsSpin);
    xferRow->addStretch();
    xferForm->addRow(xferRow);
    layout->addWidget(xferGroup);

    // Speed limits
    auto *speedGroup = new QGroupBox("Speed Limits", w);
    auto *speedLayout = new QVBoxLayout(speedGroup);
    auto *dlRow = new QHBoxLayout;
    m_dlLimitChk = new QCheckBox("Download speed limit", speedGroup);
    m_dlLimitSpin = new QSpinBox(speedGroup);
    m_dlLimitSpin->setRange(0, 100000);
    m_dlLimitSpin->setValue(700);
    m_dlLimitSpin->setFixedWidth(80);
    m_dlLimitSpin->setSuffix(" KB/s");
    dlRow->addWidget(m_dlLimitChk);
    dlRow->addWidget(m_dlLimitSpin);
    dlRow->addStretch();
    speedLayout->addLayout(dlRow);

    auto *ulRow = new QHBoxLayout;
    m_ulLimitChk = new QCheckBox("Upload speed limit", speedGroup);
    m_ulLimitSpin = new QSpinBox(speedGroup);
    m_ulLimitSpin->setRange(0, 100000);
    m_ulLimitSpin->setValue(700);
    m_ulLimitSpin->setFixedWidth(80);
    m_ulLimitSpin->setSuffix(" KB/s");
    ulRow->addWidget(m_ulLimitChk);
    ulRow->addWidget(m_ulLimitSpin);
    ulRow->addStretch();
    speedLayout->addLayout(ulRow);

    m_bwSchedulerChk = new QCheckBox("Enable Bandwidth Scheduler", speedGroup);
    auto *bwRow = new QHBoxLayout;
    bwRow->addWidget(m_bwSchedulerChk);
    auto *bwEditBtn = new QPushButton("Edit", speedGroup);
    bwEditBtn->setFixedWidth(50);
    bwRow->addWidget(bwEditBtn);
    bwRow->addStretch();
    speedLayout->addLayout(bwRow);
    layout->addWidget(speedGroup);

    // Misc
    auto *miscGroup = new QGroupBox("Miscellaneous", w);
    auto *miscLayout = new QVBoxLayout(miscGroup);

    m_cmdLineChk = new QCheckBox("Enable Command Line Support", miscGroup);
    miscLayout->addWidget(m_cmdLineChk);

    auto *cmdPwRow = new QHBoxLayout;
    cmdPwRow->addWidget(new QLabel("Command Line Password:", miscGroup));
    m_cmdPasswordEdit = new QLineEdit(miscGroup);
    m_cmdPasswordEdit->setEchoMode(QLineEdit::Password);
    cmdPwRow->addWidget(m_cmdPasswordEdit);
    miscLayout->addLayout(cmdPwRow);

    m_parallelDlChk = new QCheckBox("Download large files in parallel segments to increase the speed", miscGroup);
    miscLayout->addWidget(m_parallelDlChk);

    auto *startPwRow = new QHBoxLayout;
    m_passwordOnStartChk = new QCheckBox("Request a password when RcloneCommander starts", miscGroup);
    m_startPasswordEdit = new QLineEdit(miscGroup);
    m_startPasswordEdit->setEchoMode(QLineEdit::Password);
    m_startPasswordEdit->setMaximumWidth(200);
    startPwRow->addWidget(m_passwordOnStartChk);
    startPwRow->addWidget(m_startPasswordEdit);
    startPwRow->addStretch();
    miscLayout->addLayout(startPwRow);

    m_showHiddenChk = new QCheckBox("Show Hidden Files", miscGroup);
    miscLayout->addWidget(m_showHiddenChk);
    m_clearCompletedChk = new QCheckBox("Clear Completed (auto-remove completed transfers)", miscGroup);
    miscLayout->addWidget(m_clearCompletedChk);
    m_minimizeToTrayChk = new QCheckBox("Minimize to Tray", miscGroup);
    miscLayout->addWidget(m_minimizeToTrayChk);
    m_noRecycleBinChk = new QCheckBox("Don't move local files to the recycle bin, remove files immediately when deleted.", miscGroup);
    miscLayout->addWidget(m_noRecycleBinChk);
    layout->addWidget(miscGroup);

    layout->addStretch();
    page->setWidget(w);
    m_pages->addWidget(page);
}

void OptionsDialog::setupLogsPage() {
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    layout->setSpacing(10);

    auto *logGroup = new QGroupBox("Logging", page);
    auto *logForm = new QFormLayout(logGroup);

    m_enableLoggingChk = new QCheckBox("Enable application logging", logGroup);
    m_enableLoggingChk->setChecked(true);
    logForm->addRow("", m_enableLoggingChk);

    m_logPathEdit = new QLineEdit(logGroup);
    m_logPathEdit->setText(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/Logs");
    auto *logBrowse = new QPushButton("Browse...", logGroup);
    logBrowse->setFixedWidth(80);
    auto *logRow = new QHBoxLayout;
    logRow->addWidget(m_logPathEdit);
    logRow->addWidget(logBrowse);
    logForm->addRow("Log Directory:", logRow);

    m_logRetentionSpin = new QSpinBox(logGroup);
    m_logRetentionSpin->setRange(1, 365);
    m_logRetentionSpin->setValue(30);
    m_logRetentionSpin->setSuffix(" days");
    m_logRetentionSpin->setFixedWidth(100);
    logForm->addRow("Keep logs for:", m_logRetentionSpin);

    connect(logBrowse, &QPushButton::clicked, this, [this](){
        QString d = QFileDialog::getExistingDirectory(this, "Log Directory", m_logPathEdit->text());
        if (!d.isEmpty()) m_logPathEdit->setText(d);
    });

    layout->addWidget(logGroup);
    layout->addStretch();
    m_pages->addWidget(page);
}

void OptionsDialog::setupProxyPage() {
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);

    auto *proxyGroup = new QGroupBox("Proxy Settings", page);
    auto *proxyForm = new QFormLayout(proxyGroup);

    m_proxyTypeCombo = new QComboBox(proxyGroup);
    m_proxyTypeCombo->addItems({"No Proxy", "HTTP", "SOCKS5", "System Proxy"});
    proxyForm->addRow("Proxy Type:", m_proxyTypeCombo);

    m_proxyHostEdit = new QLineEdit(proxyGroup);
    m_proxyHostEdit->setPlaceholderText("proxy.example.com");
    proxyForm->addRow("Host:", m_proxyHostEdit);

    m_proxyPortSpin = new QSpinBox(proxyGroup);
    m_proxyPortSpin->setRange(1, 65535);
    m_proxyPortSpin->setValue(8080);
    m_proxyPortSpin->setFixedWidth(100);
    proxyForm->addRow("Port:", m_proxyPortSpin);

    m_proxyUserEdit = new QLineEdit(proxyGroup);
    proxyForm->addRow("User:", m_proxyUserEdit);

    m_proxyPassEdit = new QLineEdit(proxyGroup);
    m_proxyPassEdit->setEchoMode(QLineEdit::Password);
    proxyForm->addRow("Password:", m_proxyPassEdit);

    layout->addWidget(proxyGroup);
    layout->addStretch();
    m_pages->addWidget(page);
}

void OptionsDialog::setupEmailPage() {
    auto *page = new QScrollArea;
    page->setWidgetResizable(true);
    auto *w = new QWidget;
    auto *layout = new QVBoxLayout(w);

    auto *hintLabel = new QLabel("RcloneCommander can send emails on certain events. Enter your email configuration here.", w);
    hintLabel->setWordWrap(true);
    hintLabel->setStyleSheet("color: #aaa; font-size: 11px; padding: 4px 0;");
    layout->addWidget(hintLabel);

    // Sender
    auto *senderGroup = new QGroupBox("email Address", w);
    auto *senderForm = new QFormLayout(senderGroup);
    m_emailNameEdit = new QLineEdit(senderGroup);
    senderForm->addRow("Name:", m_emailNameEdit);
    m_emailAddrEdit = new QLineEdit(senderGroup);
    m_emailAddrEdit->setPlaceholderText("your@email.com");
    senderForm->addRow("email:", m_emailAddrEdit);
    layout->addWidget(senderGroup);

    // SMTP
    auto *smtpGroup = new QGroupBox("SMTP Server", w);
    auto *smtpForm = new QFormLayout(smtpGroup);

    auto *smtpHostRow = new QHBoxLayout;
    m_smtpServerEdit = new QLineEdit(smtpGroup);
    m_smtpPortCombo = new QComboBox(smtpGroup);
    m_smtpPortCombo->addItems({"465", "587", "25", "2525"});
    m_smtpPortCombo->setFixedWidth(80);
    smtpHostRow->addWidget(m_smtpServerEdit);
    smtpHostRow->addWidget(new QLabel("Port:"));
    smtpHostRow->addWidget(m_smtpPortCombo);
    smtpForm->addRow("Server:", smtpHostRow);

    m_smtpUserEdit = new QLineEdit(smtpGroup);
    smtpForm->addRow("User:", m_smtpUserEdit);
    m_smtpPassEdit = new QLineEdit(smtpGroup);
    m_smtpPassEdit->setEchoMode(QLineEdit::Password);
    smtpForm->addRow("Password:", m_smtpPassEdit);
    m_smtpSslChk = new QCheckBox("Enable SSL", smtpGroup);
    m_smtpSslChk->setChecked(true);
    smtpForm->addRow("", m_smtpSslChk);
    layout->addWidget(smtpGroup);

    // Destination
    auto *dstGroup = new QGroupBox("email", w);
    auto *dstForm = new QFormLayout(dstGroup);
    m_dstEmailEdit = new QLineEdit(dstGroup);
    dstForm->addRow("Destination email Address:", m_dstEmailEdit);

    auto *prefRow = new QHBoxLayout;
    m_emailPrefixChk = new QCheckBox("Add Prefix to the Subject", dstGroup);
    m_emailPrefixChk->setChecked(true);
    m_emailPrefixEdit = new QLineEdit(dstGroup);
    m_emailPrefixEdit->setText("[RcloneCommander]");
    m_emailPrefixEdit->setMaximumWidth(200);
    prefRow->addWidget(m_emailPrefixChk);
    prefRow->addWidget(m_emailPrefixEdit);
    prefRow->addStretch();
    dstForm->addRow("", prefRow);

    auto *testBtn = new QPushButton("Send Test email", dstGroup);
    dstForm->addRow("", testBtn);
    layout->addWidget(dstGroup);

    layout->addStretch();
    page->setWidget(w);
    m_pages->addWidget(page);
}

void OptionsDialog::onPageChanged(int row) {
    m_pages->setCurrentIndex(row);
}

void OptionsDialog::loadSettings() {
    QSettings s("RcloneCommander", "options");
    m_langCombo->setCurrentText(s.value("language", "English (United States)").toString());
    m_themeCombo->setCurrentText(s.value("theme", "Auto").toString());
    m_uploadsSpin->setValue(s.value("simultaneousUploads", 2).toInt());
    m_downloadsSpin->setValue(s.value("simultaneousDownloads", 2).toInt());
    m_dlLimitChk->setChecked(s.value("dlLimitEnabled", false).toBool());
    m_dlLimitSpin->setValue(s.value("dlLimit", 700).toInt());
    m_ulLimitChk->setChecked(s.value("ulLimitEnabled", false).toBool());
    m_ulLimitSpin->setValue(s.value("ulLimit", 700).toInt());
    m_showHiddenChk->setChecked(s.value("showHidden", false).toBool());
    m_clearCompletedChk->setChecked(s.value("clearCompleted", false).toBool());
    m_minimizeToTrayChk->setChecked(s.value("minimizeToTray", false).toBool());
    m_noRecycleBinChk->setChecked(s.value("noRecycleBin", false).toBool());
}

void OptionsDialog::saveSettings() {
    QSettings s("RcloneCommander", "options");
    s.setValue("language", m_langCombo->currentText());
    s.setValue("theme", m_themeCombo->currentText());
    s.setValue("simultaneousUploads", m_uploadsSpin->value());
    s.setValue("simultaneousDownloads", m_downloadsSpin->value());
    s.setValue("dlLimitEnabled", m_dlLimitChk->isChecked());
    s.setValue("dlLimit", m_dlLimitSpin->value());
    s.setValue("ulLimitEnabled", m_ulLimitChk->isChecked());
    s.setValue("ulLimit", m_ulLimitSpin->value());
    s.setValue("showHidden", m_showHiddenChk->isChecked());
    s.setValue("clearCompleted", m_clearCompletedChk->isChecked());
    s.setValue("minimizeToTray", m_minimizeToTrayChk->isChecked());
    s.setValue("noRecycleBin", m_noRecycleBinChk->isChecked());
}

void OptionsDialog::onAccept() {
    saveSettings();
    accept();
}

int OptionsDialog::simultaneousUploads() const { return m_uploadsSpin->value(); }
int OptionsDialog::simultaneousDownloads() const { return m_downloadsSpin->value(); }
bool OptionsDialog::showHiddenFiles() const { return m_showHiddenChk->isChecked(); }
bool OptionsDialog::minimizeToTray() const { return m_minimizeToTrayChk->isChecked(); }
bool OptionsDialog::clearCompleted() const { return m_clearCompletedChk->isChecked(); }
int OptionsDialog::downloadSpeedLimit() const { return m_dlLimitSpin->value(); }
int OptionsDialog::uploadSpeedLimit() const { return m_ulLimitSpin->value(); }
bool OptionsDialog::downloadLimitEnabled() const { return m_dlLimitChk->isChecked(); }
bool OptionsDialog::uploadLimitEnabled() const { return m_ulLimitChk->isChecked(); }
