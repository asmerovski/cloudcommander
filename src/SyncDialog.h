#pragma once
#include <QDialog>
#include <QLineEdit>
#include <QCheckBox>
#include <QSpinBox>
#include <QComboBox>
#include <QPlainTextEdit>
#include <QProgressBar>
#include <QLabel>
#include <QPushButton>
#include <QProcess>
#include "RcloneBackend.h"

class SyncDialog : public QDialog {
    Q_OBJECT
public:
    explicit SyncDialog(RcloneBackend *backend, const QString &src = QString(),
                        const QString &dst = QString(), QWidget *parent = nullptr);

private slots:
    void onStart();
    void onStop();
    void onDryRun();
    void onReadOutput();
    void onProcessFinished(int code);
    void browseSrc();
    void browseDst();

private:
    void setupUI();
    void appendLog(const QString &line, bool isError = false);

    RcloneBackend *m_backend;
    QProcess *m_process = nullptr;

    QLineEdit *m_srcEdit;
    QLineEdit *m_dstEdit;
    QCheckBox *m_deleteChk;
    QCheckBox *m_compressChk;
    QCheckBox *m_checksumChk;
    QCheckBox *m_dryRunChk;
    QSpinBox *m_bwSpin;
    QCheckBox *m_bwChk;

    QPlainTextEdit *m_logView;
    QProgressBar *m_progressBar;
    QLabel *m_statusLabel;
    QPushButton *m_startBtn;
    QPushButton *m_stopBtn;
};
