#include "SyncDialog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QFormLayout>
#include <QGridLayout>
#include <QFileDialog>
#include <QDialogButtonBox>
#include <QScrollBar>
#include <QDateTime>

SyncDialog::SyncDialog(RcloneBackend *backend, const QString &src, const QString &dst, QWidget *parent)
    : QDialog(parent), m_backend(backend)
{
    setWindowTitle("Synchronize");
    setMinimumSize(700, 560);
    setupUI();

    if (!src.isEmpty()) m_srcEdit->setText(src);
    if (!dst.isEmpty()) m_dstEdit->setText(dst);
}

void SyncDialog::setupUI() {
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(8);

    // Source / Destination
    auto *pathGroup = new QGroupBox("Paths", this);
    auto *pathLayout = new QFormLayout(pathGroup);

    auto *srcRow = new QHBoxLayout;
    m_srcEdit = new QLineEdit(pathGroup);
    auto *srcBrowse = new QPushButton("Browse...", pathGroup);
    srcBrowse->setFixedWidth(80);
    srcRow->addWidget(m_srcEdit);
    srcRow->addWidget(srcBrowse);
    pathLayout->addRow("Source:", srcRow);

    auto *dstRow = new QHBoxLayout;
    m_dstEdit = new QLineEdit(pathGroup);
    auto *dstBrowse = new QPushButton("Browse...", pathGroup);
    dstBrowse->setFixedWidth(80);
    dstRow->addWidget(m_dstEdit);
    dstRow->addWidget(dstBrowse);
    pathLayout->addRow("Destination:", dstRow);

    connect(srcBrowse, &QPushButton::clicked, this, &SyncDialog::browseSrc);
    connect(dstBrowse, &QPushButton::clicked, this, &SyncDialog::browseDst);
    mainLayout->addWidget(pathGroup);

    // Options
    auto *optGroup = new QGroupBox("Options", this);
    auto *optLayout = new QGridLayout(optGroup);

    m_deleteChk = new QCheckBox("Delete extraneous files in destination", optGroup);
    m_compressChk = new QCheckBox("Compress during transfer", optGroup);
    m_checksumChk = new QCheckBox("Use checksum instead of modification time", optGroup);
    m_dryRunChk = new QCheckBox("Dry run (simulate only, no actual changes)", optGroup);

    m_bwChk = new QCheckBox("Bandwidth limit:", optGroup);
    m_bwSpin = new QSpinBox(optGroup);
    m_bwSpin->setRange(0, 100000);
    m_bwSpin->setSuffix(" KB/s");
    m_bwSpin->setValue(0);
    m_bwSpin->setEnabled(false);

    auto *bwRow = new QHBoxLayout;
    bwRow->addWidget(m_bwChk);
    bwRow->addWidget(m_bwSpin);
    bwRow->addStretch();

    optLayout->addWidget(m_deleteChk, 0, 0);
    optLayout->addWidget(m_compressChk, 0, 1);
    optLayout->addWidget(m_checksumChk, 1, 0);
    optLayout->addWidget(m_dryRunChk, 1, 1);
    optLayout->addLayout(bwRow, 2, 0, 1, 2);

    connect(m_bwChk, &QCheckBox::toggled, m_bwSpin, &QSpinBox::setEnabled);
    mainLayout->addWidget(optGroup);

    // Progress
    m_progressBar = new QProgressBar(this);
    m_progressBar->setRange(0, 100);
    m_progressBar->setValue(0);
    m_progressBar->setTextVisible(true);
    m_progressBar->setFixedHeight(18);
    m_progressBar->setStyleSheet("QProgressBar { background: #2d2d2d; border: 1px solid #555; border-radius: 3px; color: #fff; } QProgressBar::chunk { background: #2d7dd2; border-radius: 3px; }");
    mainLayout->addWidget(m_progressBar);

    m_statusLabel = new QLabel("Ready", this);
    m_statusLabel->setStyleSheet("color: #aaa; font-size: 11px;");
    mainLayout->addWidget(m_statusLabel);

    // Log
    auto *logGroup = new QGroupBox("Output Log", this);
    auto *logLayout = new QVBoxLayout(logGroup);
    m_logView = new QPlainTextEdit(logGroup);
    m_logView->setReadOnly(true);
    m_logView->setMaximumBlockCount(5000);
    m_logView->setStyleSheet("background: #111; color: #ccc; font-family: monospace; font-size: 11px; border: none;");
    logLayout->addWidget(m_logView);
    mainLayout->addWidget(logGroup, 1);

    // Buttons
    auto *btnLayout = new QHBoxLayout;
    m_startBtn = new QPushButton("Start Sync", this);
    m_startBtn->setStyleSheet("QPushButton { background: #1a5c1a; color: #fff; border: 1px solid #2a7a2a; border-radius: 4px; padding: 6px 20px; font-size: 12px; } QPushButton:hover { background: #226622; }");

    m_stopBtn = new QPushButton("Stop", this);
    m_stopBtn->setEnabled(false);
    m_stopBtn->setStyleSheet("QPushButton { background: #5c1a1a; color: #fff; border: 1px solid #7a2a2a; border-radius: 4px; padding: 6px 20px; font-size: 12px; } QPushButton:hover { background: #662222; } QPushButton:disabled { opacity: 0.5; }");

    auto *closeBtn = new QPushButton("Close", this);
    closeBtn->setStyleSheet("QPushButton { background: #2d2d2d; color: #ccc; border: 1px solid #555; border-radius: 4px; padding: 6px 20px; font-size: 12px; } QPushButton:hover { background: #3d3d3d; }");

    btnLayout->addWidget(m_startBtn);
    btnLayout->addWidget(m_stopBtn);
    btnLayout->addStretch();
    btnLayout->addWidget(closeBtn);
    mainLayout->addLayout(btnLayout);

    connect(m_startBtn, &QPushButton::clicked, this, &SyncDialog::onStart);
    connect(m_stopBtn, &QPushButton::clicked, this, &SyncDialog::onStop);
    connect(closeBtn, &QPushButton::clicked, this, &QDialog::close);

    // Dark styling
    setStyleSheet(R"(
        QDialog { background: #1e1e1e; color: #ddd; }
        QGroupBox { border: 1px solid #444; border-radius: 4px; margin-top: 8px; color: #bbb; font-size: 12px; padding: 8px; }
        QGroupBox::title { subcontrol-origin: margin; subcontrol-position: top left; padding: 0 4px; }
        QLineEdit { background: #2a2a2a; border: 1px solid #555; color: #eee; padding: 4px; border-radius: 3px; }
        QCheckBox { color: #ccc; }
        QSpinBox { background: #2a2a2a; border: 1px solid #555; color: #eee; padding: 2px; }
        QPushButton { font-size: 11px; }
        QLabel { color: #ccc; }
    )");
}

void SyncDialog::onStart() {
    if (m_srcEdit->text().isEmpty() || m_dstEdit->text().isEmpty()) {
        appendLog("Error: Source and destination are required.", true);
        return;
    }

    m_logView->clear();
    m_progressBar->setValue(0);
    m_startBtn->setEnabled(false);
    m_stopBtn->setEnabled(true);
    m_statusLabel->setText("Syncing...");

    m_process = m_backend->sync(
        m_srcEdit->text().trimmed(),
        m_dstEdit->text().trimmed(),
        m_dryRunChk->isChecked(),
        m_deleteChk->isChecked(),
        m_compressChk->isChecked(),
        m_bwChk->isChecked() ? m_bwSpin->value() : 0,
        m_checksumChk->isChecked(),
        this
    );

    connect(m_process, &QProcess::readyReadStandardOutput, this, &SyncDialog::onReadOutput);
    connect(m_process, &QProcess::readyReadStandardError, this, &SyncDialog::onReadOutput);
    connect(m_process, QOverload<int,QProcess::ExitStatus>::of(&QProcess::finished),
            this, &SyncDialog::onProcessFinished);
}

void SyncDialog::onStop() {
    if (m_process) {
        m_process->kill();
        appendLog("--- Stopped by user ---");
    }
}

void SyncDialog::onDryRun() {
    m_dryRunChk->setChecked(true);
    onStart();
}

void SyncDialog::onReadOutput() {
    if (!m_process) return;

    // Read stderr (rclone logs to stderr)
    while (m_process->canReadLine()) {
        QByteArray line = m_process->readLine().trimmed();
        if (line.isEmpty()) continue;

        // Try to parse stats
        TransferStats stats;
        if (RcloneBackend::parseStats(line, stats)) {
            m_progressBar->setValue(stats.percentage);
            QString speedStr;
            if (stats.speed > 1024*1024)
                speedStr = QString(" @ %1 MB/s").arg(stats.speed/1024/1024, 0, 'f', 1);
            else if (stats.speed > 0)
                speedStr = QString(" @ %1 KB/s").arg(stats.speed/1024, 0, 'f', 0);

            m_statusLabel->setText(QString("Transferred: %1/%2 files%3 ETA: %4")
                .arg(stats.files).arg(stats.totalFiles > 0 ? stats.totalFiles : stats.files)
                .arg(speedStr).arg(stats.eta.isEmpty() ? "?" : stats.eta));
        }

        appendLog(QString::fromUtf8(line));
    }

    // Also drain any plain stderr
    QByteArray extraErr = m_process->readAllStandardError();
    if (!extraErr.isEmpty()) {
        for (const auto &l : extraErr.split('\n')) {
            if (!l.trimmed().isEmpty())
                appendLog(QString::fromUtf8(l.trimmed()), true);
        }
    }
}

void SyncDialog::onProcessFinished(int code) {
    m_startBtn->setEnabled(true);
    m_stopBtn->setEnabled(false);

    if (code == 0) {
        m_progressBar->setValue(100);
        m_statusLabel->setText("Sync completed successfully.");
        appendLog("--- Sync completed successfully ---");
    } else if (code < 0) {
        m_statusLabel->setText("Stopped.");
    } else {
        m_statusLabel->setText(QString("Sync finished with errors (exit code %1).").arg(code));
        appendLog(QString("--- Finished with exit code %1 ---").arg(code), true);
    }
    m_process = nullptr;
}

void SyncDialog::appendLog(const QString &line, bool isError) {
    QString ts = QDateTime::currentDateTime().toString("hh:mm:ss");
    QString html = QString("<span style='color:%1'>[%2] %3</span>")
        .arg(isError ? "#f88" : "#ccc")
        .arg(ts)
        .arg(line.toHtmlEscaped());
    m_logView->appendHtml(html);
    m_logView->verticalScrollBar()->setValue(m_logView->verticalScrollBar()->maximum());
}

void SyncDialog::browseSrc() {
    QString dir = QFileDialog::getExistingDirectory(this, "Select Source", m_srcEdit->text());
    if (!dir.isEmpty()) m_srcEdit->setText(dir);
}

void SyncDialog::browseDst() {
    QString dir = QFileDialog::getExistingDirectory(this, "Select Destination", m_dstEdit->text());
    if (!dir.isEmpty()) m_dstEdit->setText(dir);
}
