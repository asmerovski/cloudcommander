#include "FileBrowserPanel.h"
#include <QFileSystemModel>
#include <QHeaderView>
#include <QMessageBox>
#include <QInputDialog>
#include <QDir>
#include <QFileInfo>
#include <QDateTime>
#include <QApplication>
#include <QStyle>
#include <QAction>
#include <QToolButton>
#include <QSplitter>
#include <QDebug>
#include <QProcess>
#include <QDirIterator>

FileBrowserPanel::FileBrowserPanel(RcloneBackend *backend, QWidget *parent)
    : QWidget(parent), m_backend(backend)
{
    m_mainLayout = new QVBoxLayout(this);
    m_mainLayout->setContentsMargins(0, 0, 0, 0);
    m_mainLayout->setSpacing(0);

    setupToolbar();
    setupView();

    // Filter bar
    auto *filterWidget = new QWidget(this);
    auto *filterLayout = new QHBoxLayout(filterWidget);
    filterLayout->setContentsMargins(4, 2, 4, 2);
    auto *filterLabel = new QLabel("Filter:", filterWidget);
    filterLabel->setStyleSheet("color: #aaa; font-size: 11px;");
    m_filterEdit = new QLineEdit(filterWidget);
    m_filterEdit->setPlaceholderText("Type to filter...");
    m_filterEdit->setStyleSheet("background: #2a2a2a; border: 1px solid #555; color: #eee; border-radius: 2px; padding: 2px;");
    m_filterEdit->setMaximumHeight(22);
    filterLayout->addWidget(filterLabel);
    filterLayout->addWidget(m_filterEdit);
    filterWidget->setStyleSheet("background: #222;");
    m_mainLayout->addWidget(filterWidget);

    m_mainLayout->addWidget(m_view, 1);

    // Status bar
    m_statusLabel = new QLabel("Ready", this);
    m_statusLabel->setStyleSheet("color: #aaa; font-size: 11px; padding: 2px 6px; background: #1a1a1a; border-top: 1px solid #333;");
    m_statusLabel->setFixedHeight(20);
    m_mainLayout->addWidget(m_statusLabel);

    connect(m_filterEdit, &QLineEdit::textChanged, this, &FileBrowserPanel::onFilter);
    connect(m_view, &QTreeView::activated, this, &FileBrowserPanel::onItemActivated);
    connect(m_view, &QTreeView::customContextMenuRequested, this, &FileBrowserPanel::onContextMenu);
    connect(m_view->selectionModel(), &QItemSelectionModel::selectionChanged,
            this, &FileBrowserPanel::onSelectionChanged);
}

void FileBrowserPanel::setupToolbar() {
    m_breadcrumb = new BreadcrumbBar(this);
    m_mainLayout->addWidget(m_breadcrumb);

    connect(m_breadcrumb, &BreadcrumbBar::pathChanged, this, &FileBrowserPanel::navigateTo);
    connect(m_breadcrumb, &BreadcrumbBar::refreshRequested, this, &FileBrowserPanel::refresh);
}

void FileBrowserPanel::setupView() {
    m_model = new QStandardItemModel(this);
    m_model->setHorizontalHeaderLabels({"Name", "Size", "Date Modified", "Type"});

    m_proxy = new QSortFilterProxyModel(this);
    m_proxy->setSourceModel(m_model);
    m_proxy->setFilterKeyColumn(ColName);
    m_proxy->setFilterCaseSensitivity(Qt::CaseInsensitive);
    m_proxy->setSortCaseSensitivity(Qt::CaseInsensitive);

    m_view = new QTreeView(this);
    m_view->setModel(m_proxy);
    m_view->setRootIsDecorated(false);
    m_view->setAlternatingRowColors(true);
    m_view->setSortingEnabled(true);
    m_view->setSelectionMode(QAbstractItemView::ExtendedSelection);
    m_view->setContextMenuPolicy(Qt::CustomContextMenu);
    m_view->setUniformRowHeights(true);
    m_view->setAnimated(false);
    m_view->header()->setStretchLastSection(false);
    m_view->header()->setSectionResizeMode(ColName, QHeaderView::Stretch);
    m_view->header()->setSectionResizeMode(ColSize, QHeaderView::ResizeToContents);
    m_view->header()->setSectionResizeMode(ColDate, QHeaderView::ResizeToContents);
    m_view->header()->setSectionResizeMode(ColType, QHeaderView::ResizeToContents);
    m_view->sortByColumn(ColName, Qt::AscendingOrder);

    m_view->setStyleSheet(R"(
        QTreeView {
            background-color: #1e1e1e;
            alternate-background-color: #232323;
            color: #ddd;
            border: none;
            font-size: 12px;
        }
        QTreeView::item:selected {
            background-color: #2d5a8e;
            color: #fff;
        }
        QTreeView::item:hover {
            background-color: #2a3a4a;
        }
        QHeaderView::section {
            background-color: #2d2d2d;
            color: #aaa;
            border: none;
            border-right: 1px solid #444;
            border-bottom: 1px solid #444;
            padding: 4px 6px;
            font-size: 11px;
        }
        QHeaderView::section:hover { background-color: #3a3a3a; }
    )");
}

void FileBrowserPanel::navigateTo(const QString &path) {
    if (m_activeProcess) {
        m_activeProcess->kill();
        m_activeProcess = nullptr;
    }

    m_currentPath = path;
    m_breadcrumb->setPath(path);
    m_model->removeRows(0, m_model->rowCount());
    m_statusLabel->setText("Loading...");

    // Add ".." entry (go up) unless at root
    bool atRoot = path == "/" || (path.contains(':') && !path.contains('/') && path.endsWith(':'));
    if (!atRoot) {
        RcloneFile up;
        up.name = "..";
        up.isDir = true;
        up.size = -1;
        addFileRow(up);
    }

    if (path.contains(':')) {
        // Cloud/rclone path
        auto *proc = m_backend->listDir(path, this);
        m_activeProcess = proc;
        connect(proc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
                this, [this, proc](int code, QProcess::ExitStatus) {
            if (proc != m_activeProcess) { proc->deleteLater(); return; }
            m_activeProcess = nullptr;
            if (code == 0) {
                auto files = RcloneBackend::parseListJson(proc->readAllStandardOutput());
                // Add dirs first, then files
                QList<RcloneFile> dirs, regular;
                for (const auto &f : files)
                    (f.isDir ? dirs : regular).append(f);
                for (const auto &f : dirs) addFileRow(f);
                for (const auto &f : regular) addFileRow(f);
                m_files = files;
                m_statusLabel->setText(QString("%1 items").arg(files.size()));
            } else {
                QString err = proc->readAllStandardError();
                m_statusLabel->setText("Error: " + err.trimmed().left(80));
            }
            proc->deleteLater();
        });
    } else {
        // Local path
        populateLocal(path);
    }

    emit pathChanged(path);
    emit titleChanged(title());
}

void FileBrowserPanel::populateLocal(const QString &path) {
    QDir dir(path);
    if (!dir.exists()) {
        m_statusLabel->setText("Path does not exist");
        return;
    }

    m_files.clear();
    auto entries = dir.entryInfoList(QDir::AllEntries | QDir::NoDotAndDotDot,
                                     QDir::DirsFirst | QDir::Name);
    for (const auto &fi : entries) {
        RcloneFile f;
        f.name = fi.fileName();
        f.path = fi.filePath();
        f.size = fi.isDir() ? -1 : fi.size();
        f.modTime = fi.lastModified();
        f.isDir = fi.isDir();
        f.mimeType = fi.suffix();
        m_files.append(f);
        addFileRow(f);
    }
    m_statusLabel->setText(QString("%1 items").arg(entries.size()));
}

void FileBrowserPanel::addFileRow(const RcloneFile &f) {
    QIcon icon;
    if (f.name == "..") {
        icon = QIcon::fromTheme("go-up", style()->standardIcon(QStyle::SP_FileDialogToParent));
    } else if (f.isDir) {
        icon = QIcon::fromTheme("folder", style()->standardIcon(QStyle::SP_DirIcon));
    } else {
        icon = QIcon::fromTheme("text-x-generic", style()->standardIcon(QStyle::SP_FileIcon));
    }

    auto *nameItem = new QStandardItem(icon, f.name);
    nameItem->setEditable(false);
    nameItem->setData(QVariant::fromValue(f), Qt::UserRole);

    auto *sizeItem = new QStandardItem(f.name == ".." ? "" : (f.isDir ? "<DIR>" : formatSize(f.size)));
    sizeItem->setEditable(false);
    sizeItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
    sizeItem->setData(f.size, Qt::UserRole);

    auto *dateItem = new QStandardItem(f.name == ".." ? "" :
        (f.modTime.isValid() ? f.modTime.toString("yyyy-MM-dd HH:mm") : ""));
    dateItem->setEditable(false);

    auto *typeItem = new QStandardItem(f.isDir ? "Folder" : f.mimeType);
    typeItem->setEditable(false);

    m_model->appendRow({nameItem, sizeItem, dateItem, typeItem});
}

void FileBrowserPanel::onItemActivated(const QModelIndex &idx) {
    auto srcIdx = m_proxy->mapToSource(idx);
    auto *item = m_model->item(srcIdx.row(), ColName);
    if (!item) return;
    auto f = item->data(Qt::UserRole).value<RcloneFile>();

    if (f.name == "..") {
        onNavigateUp();
        return;
    }
    if (f.isDir) {
        QString newPath;
        if (m_currentPath.contains(':')) {
            // Cloud
            newPath = m_currentPath.endsWith(':') ? m_currentPath + f.name
                                                   : m_currentPath + "/" + f.name;
        } else {
            newPath = m_currentPath.endsWith('/') ? m_currentPath + f.name
                                                  : m_currentPath + "/" + f.name;
        }
        navigateTo(newPath);
    }
}

void FileBrowserPanel::onNavigateUp() {
    if (m_currentPath.isEmpty() || m_currentPath == "/") return;

    if (m_currentPath.contains(':')) {
        // Cloud path
        int lastSlash = m_currentPath.lastIndexOf('/');
        if (lastSlash > m_currentPath.indexOf(':')) {
            navigateTo(m_currentPath.left(lastSlash));
        } else {
            // Back to remote root (show all remotes? or just remote:)
            int colon = m_currentPath.indexOf(':');
            navigateTo(m_currentPath.left(colon + 1));
        }
    } else {
        QDir dir(m_currentPath);
        dir.cdUp();
        navigateTo(dir.absolutePath());
    }
}

void FileBrowserPanel::onContextMenu(const QPoint &pos) {
    QMenu menu(this);

    auto sel = selectedFiles();
    bool hasSelection = !sel.isEmpty();

    auto *openAct = menu.addAction(QIcon::fromTheme("document-open"), "Open");
    openAct->setEnabled(hasSelection && !sel.first().isDir);

    menu.addSeparator();
    auto *copyAct = menu.addAction(QIcon::fromTheme("edit-copy"), "Copy to Other Panel\tF5");
    auto *moveAct = menu.addAction(QIcon::fromTheme("edit-cut"), "Move to Other Panel\tF6");
    copyAct->setEnabled(hasSelection);
    moveAct->setEnabled(hasSelection);

    menu.addSeparator();
    auto *newFolderAct = menu.addAction(QIcon::fromTheme("folder-new"), "New Folder\tF7");
    auto *deleteAct = menu.addAction(QIcon::fromTheme("edit-delete"), "Delete\tDel");
    deleteAct->setEnabled(hasSelection);
    auto *renameAct = menu.addAction(QIcon::fromTheme("document-edit"), "Rename\tF2");
    renameAct->setEnabled(hasSelection && sel.size() == 1);

    menu.addSeparator();
    auto *refreshAct = menu.addAction(QIcon::fromTheme("view-refresh"), "Refresh\tF5");

    auto *chosen = menu.exec(m_view->mapToGlobal(pos));
    if (chosen == newFolderAct) onNewFolder();
    else if (chosen == deleteAct) onDelete();
    else if (chosen == renameAct) onRename();
    else if (chosen == refreshAct) refresh();
}

void FileBrowserPanel::onNewFolder() {
    bool ok;
    QString name = QInputDialog::getText(this, "New Folder", "Folder name:", QLineEdit::Normal, "NewFolder", &ok);
    if (!ok || name.trimmed().isEmpty()) return;

    QString newPath = m_currentPath.endsWith('/') || m_currentPath.endsWith(':')
        ? m_currentPath + name : m_currentPath + "/" + name;

    auto *proc = m_backend->mkdir(newPath, this);
    connect(proc, QOverload<int,QProcess::ExitStatus>::of(&QProcess::finished),
            this, [this, proc](int code, QProcess::ExitStatus) {
        if (code != 0)
            QMessageBox::warning(this, "Error", "Failed to create folder:\n" + proc->readAllStandardError());
        proc->deleteLater();
        refresh();
    });
}

void FileBrowserPanel::onDelete() {
    auto sel = selectedFiles();
    if (sel.isEmpty()) return;

    QString msg = sel.size() == 1
        ? QString("Delete '%1'?").arg(sel.first().name)
        : QString("Delete %1 items?").arg(sel.size());

    if (QMessageBox::question(this, "Delete", msg) != QMessageBox::Yes) return;

    for (const auto &f : sel) {
        QString fullPath = m_currentPath.contains(':')
            ? (m_currentPath.endsWith(':') ? m_currentPath + f.name : m_currentPath + "/" + f.name)
            : (m_currentPath + "/" + f.name);

        auto *proc = new QProcess(this);
        proc->setProgram(m_backend->rclonePath());
        if (f.isDir)
            proc->setArguments({"purge", fullPath});
        else
            proc->setArguments({"deletefile", fullPath});
        connect(proc, QOverload<int,QProcess::ExitStatus>::of(&QProcess::finished),
                this, [this, proc](int, QProcess::ExitStatus) {
            proc->deleteLater();
            refresh();
        });
        proc->start();
    }
}

void FileBrowserPanel::onRename() {
    auto sel = selectedFiles();
    if (sel.size() != 1) return;

    bool ok;
    QString newName = QInputDialog::getText(this, "Rename", "New name:",
                                             QLineEdit::Normal, sel.first().name, &ok);
    if (!ok || newName.trimmed().isEmpty() || newName == sel.first().name) return;

    QString base = m_currentPath.endsWith(':') ? m_currentPath : m_currentPath + "/";
    QString src = base + sel.first().name;
    QString dst = base + newName;

    auto *proc = m_backend->rename(src, dst, this);
    connect(proc, QOverload<int,QProcess::ExitStatus>::of(&QProcess::finished),
            this, [this, proc](int code, QProcess::ExitStatus) {
        if (code != 0)
            QMessageBox::warning(this, "Error", "Rename failed:\n" + proc->readAllStandardError());
        proc->deleteLater();
        refresh();
    });
}

void FileBrowserPanel::onFilter(const QString &text) {
    m_proxy->setFilterWildcard("*" + text + "*");
}

void FileBrowserPanel::onSelectionChanged() {
    auto sel = selectedFiles();
    if (sel.isEmpty()) {
        m_statusLabel->setText(QString("%1 items").arg(m_files.size()));
    } else {
        qint64 total = 0;
        for (const auto &f : sel) total += qMax(0LL, f.size);
        m_statusLabel->setText(QString("%1 selected, %2 total").arg(sel.size()).arg(formatSize(total)));
    }
}

void FileBrowserPanel::onRcloneFinished(int code) {
    if (code != 0) {
        m_statusLabel->setText("Operation failed");
    }
    refresh();
}

void FileBrowserPanel::refresh() {
    navigateTo(m_currentPath);
}

void FileBrowserPanel::copySelectedTo(const QString &dstPath) {
    auto sel = selectedFiles();
    if (sel.isEmpty()) return;
    emit copyRequested(sel, m_currentPath, dstPath);
}

void FileBrowserPanel::moveSelectedTo(const QString &dstPath) {
    auto sel = selectedFiles();
    if (sel.isEmpty()) return;
    emit moveRequested(sel, m_currentPath, dstPath);
}

QList<RcloneFile> FileBrowserPanel::selectedFiles() const {
    QList<RcloneFile> result;
    auto indices = m_view->selectionModel()->selectedRows();
    for (const auto &proxyIdx : indices) {
        auto srcIdx = m_proxy->mapToSource(proxyIdx);
        auto *item = m_model->item(srcIdx.row(), ColName);
        if (!item) continue;
        auto f = item->data(Qt::UserRole).value<RcloneFile>();
        if (f.name != "..") result.append(f);
    }
    return result;
}

QString FileBrowserPanel::title() const {
    if (m_currentPath.isEmpty()) return "No location";
    if (m_currentPath.contains(':')) {
        int colon = m_currentPath.indexOf(':');
        return m_currentPath.left(colon); // remote name
    }
    QDir d(m_currentPath);
    return d.dirName().isEmpty() ? "/" : d.dirName();
}

QString FileBrowserPanel::formatSize(qint64 bytes) const {
    if (bytes < 0) return "";
    if (bytes < 1024) return QString("%1 B").arg(bytes);
    if (bytes < 1024*1024) return QString("%1 KB").arg(bytes/1024.0, 0, 'f', 1);
    if (bytes < 1024*1024*1024) return QString("%1 MB").arg(bytes/(1024.0*1024), 0, 'f', 1);
    return QString("%1 GB").arg(bytes/(1024.0*1024*1024), 0, 'f', 2);
}

RcloneFile FileBrowserPanel::fileAtIndex(const QModelIndex &proxyIdx) const {
    auto src = m_proxy->mapToSource(proxyIdx);
    auto *item = m_model->item(src.row(), ColName);
    if (!item) return {};
    return item->data(Qt::UserRole).value<RcloneFile>();
}

void FileBrowserPanel::onHomeClicked() {
    navigateTo(QDir::homePath());
}
