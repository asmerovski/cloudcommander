#pragma once
#include <QDialog>
#include <QListWidget>
#include <QStackedWidget>
#include <QComboBox>
#include <QSpinBox>
#include <QCheckBox>
#include <QLineEdit>
#include <QLabel>
#include <QGroupBox>

class OptionsDialog : public QDialog {
    Q_OBJECT
public:
    explicit OptionsDialog(QWidget *parent = nullptr);

    // Expose settings for main app to read
    int simultaneousUploads() const;
    int simultaneousDownloads() const;
    bool showHiddenFiles() const;
    bool minimizeToTray() const;
    bool clearCompleted() const;
    int downloadSpeedLimit() const;
    int uploadSpeedLimit() const;
    bool downloadLimitEnabled() const;
    bool uploadLimitEnabled() const;

private slots:
    void onPageChanged(int row);
    void onAccept();

private:
    void setupUI();
    void setupGeneralPage();
    void setupLogsPage();
    void setupProxyPage();
    void setupEmailPage();
    void loadSettings();
    void saveSettings();

    QListWidget *m_pageList;
    QStackedWidget *m_pages;

    // General page
    QComboBox *m_langCombo;
    QComboBox *m_themeCombo;
    QSpinBox *m_uploadsSpin;
    QSpinBox *m_downloadsSpin;
    QCheckBox *m_dlLimitChk;
    QSpinBox *m_dlLimitSpin;
    QCheckBox *m_ulLimitChk;
    QSpinBox *m_ulLimitSpin;
    QCheckBox *m_bwSchedulerChk;
    QCheckBox *m_cmdLineChk;
    QLineEdit *m_cmdPasswordEdit;
    QCheckBox *m_parallelDlChk;
    QCheckBox *m_passwordOnStartChk;
    QLineEdit *m_startPasswordEdit;
    QCheckBox *m_showHiddenChk;
    QCheckBox *m_clearCompletedChk;
    QCheckBox *m_minimizeToTrayChk;
    QCheckBox *m_noRecycleBinChk;

    // Logs page
    QLineEdit *m_logPathEdit;
    QSpinBox *m_logRetentionSpin;
    QCheckBox *m_enableLoggingChk;

    // Proxy page
    QComboBox *m_proxyTypeCombo;
    QLineEdit *m_proxyHostEdit;
    QSpinBox *m_proxyPortSpin;
    QLineEdit *m_proxyUserEdit;
    QLineEdit *m_proxyPassEdit;

    // Email page
    QLineEdit *m_emailNameEdit;
    QLineEdit *m_emailAddrEdit;
    QLineEdit *m_smtpServerEdit;
    QComboBox *m_smtpPortCombo;
    QLineEdit *m_smtpUserEdit;
    QLineEdit *m_smtpPassEdit;
    QCheckBox *m_smtpSslChk;
    QLineEdit *m_dstEmailEdit;
    QCheckBox *m_emailPrefixChk;
    QLineEdit *m_emailPrefixEdit;
};
