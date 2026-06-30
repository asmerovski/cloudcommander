#include "SearchDialog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QHeaderView>
#include <QFileDialog>
#include <QDir>
#include <QDirIterator>
#include <QRegularExpression>
#include <QDateTime>
#include <QThread>
#include <QCoreApplication>
#include <QScrollBar>
#include <QApplication>
#include <QStyle>

SearchDialog::SearchDialog(RcloneBackend *backend, const QString &startPath, QWidget *parent)
    : QDialog(parent), m_backend(backend), m_searchRoot(startPath)
{
    setWindowTitle("Search Files");
    setMinimumSize(760, 560);
    setupUI();
    if (!startPath.isEmpty())
        m_locationEdit->setText(startPath);
}

void SearchDialog::setupUI() {
    setStyleSheet(R"(
        QDialog { background: #1e1e1e; color: #ddd; }
        QGroupBox { border:1px solid #444; border-radius:4px; margin-top:8px; color:#bbb; padding:8px; }
        QGroupBox::title { subcontrol-origin:margin; subcontrol-position:top left; padding:0 4px; }
        QLineEdit, QComboBox { background:#2a2a2a; border:1px solid #555; color:#eee;
                               padding:4px; border-radius:3px; }
        QCheckBox { color:#ccc; }
        QLabel    { color:#ccc; }
        QPushButton { background:#2d2d2d; color:#ccc; border:1px solid #555;
                      border-radius:4px; padding:5px 14px; }
        QPushButton:hover { background:#3d3d3d; }
        QTreeWidget { background:#1a1a1a; alternate-background-color:#1f1f1f;
                      color:#ddd; border:none; font-size:12px; }
        QTreeWidget::item:selected { background:#2d5a8e; }
        QHeaderView::section { background:#2d2d2d; color:#aaa; border:none;
                               border-right:1px solid #444; border-bottom:1px solid #444;
                               padding:4px 6px; font-size:11px; }
    )");

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(8);

    // ── Search criteria ──────────────────────────────────────────────────────
    auto *critGroup = new QGroupBox("Search Criteria", this);
    auto *critForm  = new QFormLayout(critGroup);

    m_patternEdit = new QLineEdit(critGroup);
    m_patternEdit->setPlaceholderText("*.txt  or  report  or  ^data.*\\.csv$");
    m_patternEdit->setMinimumWidth(300);
    critForm->addRow("Filename pattern:", m_patternEdit);

    // Location row
    auto *locRow   = new QHBoxLayout;
    m_locationEdit = new QLineEdit(critGroup);
    m_locationEdit->setPlaceholderText("/home/user  or  remote:");
    auto *browseBtn = new QPushButton("Browse…", critGroup);
    browseBtn->setFixedWidth(80);
    locRow->addWidget(m_locationEdit);
    locRow->addWidget(browseBtn);
    critForm->addRow("Search in:", locRow);
    connect(browseBtn, &QPushButton::clicked, this, [this](){
        QString d = QFileDialog::getExistingDirectory(this, "Search Root",
                        m_locationEdit->text().isEmpty() ? QDir::homePath()
                                                         : m_locationEdit->text());
        if (!d.isEmpty()) m_locationEdit->setText(d);
    });

    // Options row
    auto *optRow = new QHBoxLayout;
    m_caseChk  = new QCheckBox("Case-sensitive",  critGroup);
    m_regexChk = new QCheckBox("Use regex",        critGroup);
    m_dirsChk  = new QCheckBox("Include folders",  critGroup);
    m_dirsChk->setChecked(true);
    optRow->addWidget(m_caseChk);
    optRow->addWidget(m_regexChk);
    optRow->addWidget(m_dirsChk);
    optRow->addStretch();
    critForm->addRow("Options:", optRow);

    mainLayout->addWidget(critGroup);

    // ── Result list ──────────────────────────────────────────────────────────
    m_results = new QTreeWidget(this);
    m_results->setColumnCount(4);
    m_results->setHeaderLabels({"Name", "Path", "Size", "Modified"});
    m_results->setRootIsDecorated(false);
    m_results->setAlternatingRowColors(true);
    m_results->setSortingEnabled(true);
    m_results->setSelectionMode(QAbstractItemView::ExtendedSelection);
    m_results->header()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_results->header()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_results->header()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_results->header()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    connect(m_results, &QTreeWidget::itemActivated, this, &SearchDialog::onResultActivated);
    mainLayout->addWidget(m_results, 1);

    // ── Status + buttons ─────────────────────────────────────────────────────
    m_statusLabel = new QLabel("Enter a pattern and click Search.", this);
    m_statusLabel->setStyleSheet("color:#888; font-size:11px;");
    mainLayout->addWidget(m_statusLabel);

    auto *btnRow  = new QHBoxLayout;
    m_searchBtn   = new QPushButton("Search", this);
    m_searchBtn->setStyleSheet("QPushButton { background:#1a4c1a; color:#fff; "
        "border:1px solid #2a6a2a; padding:6px 22px; } QPushButton:hover { background:#226622; }");
    m_stopBtn     = new QPushButton("Stop", this);
    m_stopBtn->setEnabled(false);
    m_stopBtn->setStyleSheet("QPushButton { background:#4c1a1a; color:#fff; "
        "border:1px solid #6a2a2a; padding:6px 22px; } QPushButton:hover { background:#662222; } "
        "QPushButton:disabled { opacity:0.4; }");
    auto *closeBtn = new QPushButton("Close", this);
    closeBtn->setStyleSheet("QPushButton { padding:6px 22px; }");

    btnRow->addWidget(m_searchBtn);
    btnRow->addWidget(m_stopBtn);
    btnRow->addStretch();
    btnRow->addWidget(closeBtn);
    mainLayout->addLayout(btnRow);

    connect(m_searchBtn,  &QPushButton::clicked, this, &SearchDialog::onSearch);
    connect(m_stopBtn,    &QPushButton::clicked, this, &SearchDialog::onStop);
    connect(closeBtn,     &QPushButton::clicked, this, &QDialog::close);

    // Enter key triggers search
    connect(m_patternEdit, &QLineEdit::returnPressed, this, &SearchDialog::onSearch);
}

// ─── helpers ──────────────────────────────────────────────────────────────────

static QString fmtSize(qint64 b) {
    if (b < 0)           return "<DIR>";
    if (b < 1024)        return QString("%1 B").arg(b);
    if (b < 1<<20)       return QString("%1 KB").arg(b/1024.0,0,'f',1);
    if (b < 1<<30)       return QString("%1 MB").arg(b/(1<<20)/1.0,0,'f',1);
    return               QString("%1 GB").arg(b/(double)(1<<30),0,'f',2);
}

void SearchDialog::appendResult(const QString &fullPath, bool isDir, qint64 size) {
    QFileInfo fi(fullPath);
    auto *item = new QTreeWidgetItem(m_results);
    item->setIcon(0, isDir
        ? QApplication::style()->standardIcon(QStyle::SP_DirIcon)
        : QApplication::style()->standardIcon(QStyle::SP_FileIcon));
    item->setText(0, fi.fileName().isEmpty() ? fullPath : fi.fileName());
    item->setText(1, fi.absolutePath().isEmpty() ? fullPath : fi.absolutePath());
    item->setText(2, isDir ? "<DIR>" : fmtSize(size));
    item->setText(3, fi.lastModified().toString("yyyy-MM-dd HH:mm"));
    item->setData(0, Qt::UserRole, fullPath);
    item->setData(0, Qt::UserRole + 1, isDir);
    ++m_resultCount;
}

// ─── search ───────────────────────────────────────────────────────────────────

void SearchDialog::onSearch() {
    if (m_patternEdit->text().trimmed().isEmpty()) {
        m_statusLabel->setText("Please enter a filename pattern.");
        return;
    }

    // Kill any running search
    if (m_process) { m_process->kill(); m_process = nullptr; }

    m_results->clear();
    m_resultCount = 0;
    m_searchBtn->setEnabled(false);
    m_stopBtn->setEnabled(true);

    QString root   = m_locationEdit->text().trimmed();
    if (root.isEmpty()) root = QDir::homePath();
    m_searchRoot   = root;

    QString pattern = m_patternEdit->text().trimmed();
    bool useRegex   = m_regexChk->isChecked();
    bool caseSens   = m_caseChk->isChecked();
    bool inclDirs   = m_dirsChk->isChecked();

    m_statusLabel->setText(QString("Searching in %1 …").arg(root));

    bool isCloud = root.contains(':');

    if (isCloud) {
        // ── Cloud path: use rclone lsjson --recursive ──────────────────────
        auto *proc = new QProcess(this);
        m_process  = proc;
        proc->setProgram(m_backend->rclonePath());
        proc->setArguments({"lsjson", "--recursive", root});
        proc->start();

        connect(proc, &QProcess::readyReadStandardOutput, this, &SearchDialog::onReadOutput);
        connect(proc, QOverload<int,QProcess::ExitStatus>::of(&QProcess::finished),
                this, &SearchDialog::onProcessFinished);

        // Store search params in properties for use in onReadOutput
        proc->setProperty("pattern",  pattern);
        proc->setProperty("regex",    useRegex);
        proc->setProperty("caseSens", caseSens);
        proc->setProperty("inclDirs", inclDirs);
        proc->setProperty("root",     root);

    } else {
        // ── Local path: QDirIterator (runs inline but yields to event loop) ─
        QRegularExpression rx;
        if (useRegex) {
            rx = QRegularExpression(pattern,
                caseSens ? QRegularExpression::NoPatternOption
                         : QRegularExpression::CaseInsensitiveOption);
        }

        QDir::Filters filters = QDir::Files | QDir::NoDotAndDotDot;
        if (inclDirs) filters |= QDir::Dirs;

        QDirIterator it(root, filters,
                        QDirIterator::Subdirectories | QDirIterator::FollowSymlinks);

        int batch = 0;
        while (it.hasNext()) {
            if (!m_process && m_resultCount > 0) break; // stopped
            QString path = it.next();
            QFileInfo fi(path);
            QString name = fi.fileName();

            bool matched = false;
            if (useRegex) {
                matched = rx.isValid() && rx.match(name).hasMatch();
            } else {
                Qt::CaseSensitivity cs = caseSens ? Qt::CaseSensitive : Qt::CaseInsensitive;
                QRegularExpression glob = QRegularExpression(
                    QRegularExpression::wildcardToRegularExpression(pattern),
                    caseSens ? QRegularExpression::NoPatternOption
                             : QRegularExpression::CaseInsensitiveOption);
                matched = pattern.contains('*') || pattern.contains('?')
                    ? glob.match(name).hasMatch()
                    : name.contains(pattern, cs);
            }

            if (matched) {
                appendResult(path, fi.isDir(), fi.isDir() ? -1 : fi.size());
            }

            // Yield to event loop every 200 entries so UI stays responsive
            if (++batch % 200 == 0) {
                m_statusLabel->setText(QString("Searching… %1 results so far").arg(m_resultCount));
                QCoreApplication::processEvents(QEventLoop::ExcludeUserInputEvents);
            }
        }

        // local search is synchronous — mark done
        m_searchBtn->setEnabled(true);
        m_stopBtn->setEnabled(false);
        m_process = nullptr;
        m_statusLabel->setText(QString("Done. %1 result(s) found in %2")
            .arg(m_resultCount).arg(root));
    }
}

void SearchDialog::onStop() {
    if (m_process) {
        m_process->kill();
        m_process = nullptr;
    }
    m_searchBtn->setEnabled(true);
    m_stopBtn->setEnabled(false);
    m_statusLabel->setText(QString("Stopped. %1 result(s).").arg(m_resultCount));
}

void SearchDialog::onReadOutput() {
    // Cloud search: accumulate JSON then parse when done
    // (rclone lsjson outputs the whole array at once, not line by line)
}

void SearchDialog::onProcessFinished(int code) {
    if (!m_process) return; // was stopped

    QByteArray data = m_process->readAllStandardOutput();
    QString pattern  = m_process->property("pattern").toString();
    bool useRegex    = m_process->property("regex").toBool();
    bool caseSens    = m_process->property("caseSens").toBool();
    bool inclDirs    = m_process->property("inclDirs").toBool();
    QString root     = m_process->property("root").toString();

    m_process->deleteLater();
    m_process = nullptr;

    if (code == 0 && !data.isEmpty()) {
        auto files = RcloneBackend::parseListJson(data);

        QRegularExpression rx;
        if (useRegex) {
            rx = QRegularExpression(pattern,
                caseSens ? QRegularExpression::NoPatternOption
                         : QRegularExpression::CaseInsensitiveOption);
        }

        for (const auto &f : files) {
            if (f.isDir && !inclDirs) continue;

            bool matched = false;
            if (useRegex) {
                matched = rx.isValid() && rx.match(f.name).hasMatch();
            } else {
                Qt::CaseSensitivity cs = caseSens ? Qt::CaseSensitive : Qt::CaseInsensitive;
                if (pattern.contains('*') || pattern.contains('?')) {
                    QRegularExpression glob(
                        QRegularExpression::wildcardToRegularExpression(pattern),
                        caseSens ? QRegularExpression::NoPatternOption
                                 : QRegularExpression::CaseInsensitiveOption);
                    matched = glob.match(f.name).hasMatch();
                } else {
                    matched = f.name.contains(pattern, cs);
                }
            }

            if (matched) {
                QString sep  = root.endsWith(':') ? "" : "/";
                QString full = root + sep + f.path;
                appendResult(full, f.isDir, f.size);
            }
        }
    }

    m_searchBtn->setEnabled(true);
    m_stopBtn->setEnabled(false);
    m_statusLabel->setText(code == 0
        ? QString("Done. %1 result(s) found.").arg(m_resultCount)
        : QString("Search failed (exit %1). %2 result(s).").arg(code).arg(m_resultCount));
}

void SearchDialog::onResultActivated(QTreeWidgetItem *item, int) {
    QString path  = item->data(0, Qt::UserRole).toString();
    bool    isDir = item->data(0, Qt::UserRole + 1).toBool();
    if (isDir) {
        emit navigateRequested(path);
        close();
    } else {
        QFileInfo fi(path);
        emit navigateRequested(fi.absolutePath());
        close();
    }
}
