#include "MainWindow.h"
#include "SyncDialog.h"
#include "SchedulerDialog.h"
#include "AccountDialog.h"
#include "OptionsDialog.h"
#include "SearchDialog.h"

#include <QApplication>
#include <QSplitter>
#include <QToolButton>
#include <QAction>
#include <QMenuBar>
#include <QMenu>
#include <QSettings>
#include <QStorageInfo>
#include <QDir>
#include <QKeyEvent>
#include <QMessageBox>
#include <QCloseEvent>
#include <QDebug>
#include <QProcess>
#include <QTimer>
#include <QStandardPaths>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    setWindowTitle("Rclone Commander");
    setMinimumSize(1100, 700);

    m_backend = new RcloneBackend(this);

    applyTheme();
    setupToolBar();
    setupPanels();
    setupSidebar();
    setupTransferDock();
    setupStatusBar();

    m_fileOps = new FileOperations(m_backend, m_transferWidget, this);
    connect(m_fileOps, &FileOperations::operationStarted, this, &MainWindow::onStatusMessage);
    connect(m_fileOps, &FileOperations::refreshDest, this, [this]{ m_rightPanel->currentPanel()->refresh(); });
    connect(m_fileOps, &FileOperations::refreshSource, this, [this]{ m_leftPanel->currentPanel()->refresh(); });

    connect(&AccountManager::instance(), &AccountManager::accountAdded, this, &MainWindow::onAccountAdded);
    connect(&AccountManager::instance(), &AccountManager::accountRemoved, this, &MainWindow::onAccountRemoved);

    populateSidebar();
    restoreWindowState();

    // Check rclone availability
    QTimer::singleShot(500, this, [this]() {
        if (!RcloneBackend::isAvailable()) {
            m_rcloneVersionLabel->setText("⚠ rclone not found");
            m_rcloneVersionLabel->setStyleSheet("color: #f88; font-size: 11px; padding: 0 6px;");
            QMessageBox::warning(this, "rclone not found",
                "rclone was not found in PATH.\n\nPlease install rclone:\n  sudo apt install rclone\n\nor download from https://rclone.org/downloads/");
        } else {
            QString ver = RcloneBackend::version();
            m_rcloneVersionLabel->setText(ver.isEmpty() ? "rclone OK" : ver);
        }
    });
}

MainWindow::~MainWindow() {
    saveWindowState();
}

void MainWindow::applyTheme() {
    qApp->setStyle("Fusion");
    QPalette p;
    p.setColor(QPalette::Window,          QColor(30, 30, 30));
    p.setColor(QPalette::WindowText,      QColor(220, 220, 220));
    p.setColor(QPalette::Base,            QColor(20, 20, 20));
    p.setColor(QPalette::AlternateBase,   QColor(35, 35, 35));
    p.setColor(QPalette::ToolTipBase,     QColor(50, 50, 50));
    p.setColor(QPalette::ToolTipText,     QColor(220, 220, 220));
    p.setColor(QPalette::Text,            QColor(220, 220, 220));
    p.setColor(QPalette::Button,          QColor(45, 45, 45));
    p.setColor(QPalette::ButtonText,      QColor(220, 220, 220));
    p.setColor(QPalette::BrightText,      Qt::white);
    p.setColor(QPalette::Link,            QColor(80, 160, 255));
    p.setColor(QPalette::Highlight,       QColor(45, 90, 142));
    p.setColor(QPalette::HighlightedText, Qt::white);
    p.setColor(QPalette::Disabled, QPalette::Text,       QColor(100, 100, 100));
    p.setColor(QPalette::Disabled, QPalette::ButtonText, QColor(100, 100, 100));
    qApp->setPalette(p);

    qApp->setStyleSheet(R"(
        QMainWindow { background: #1e1e1e; }
        QMenuBar { background: #252525; color: #ccc; border-bottom: 1px solid #333; }
        QMenuBar::item:selected { background: #3d5a8e; }
        QMenu { background: #252525; color: #ccc; border: 1px solid #444; }
        QMenu::item:selected { background: #2d5a8e; }
        QMenu::separator { background: #444; height: 1px; margin: 3px 0; }
        QToolBar { background: #252525; border-bottom: 1px solid #333; spacing: 4px; padding: 4px; }
        QToolButton { color: #ccc; background: transparent; border: none; border-radius: 4px; padding: 4px 8px; font-size: 11px; }
        QToolButton:hover { background: #3d3d3d; }
        QToolButton:pressed { background: #2d4a6a; }
        QToolButton:checked { background: #2d4a6a; color: #fff; }
        QStatusBar { background: #1a1a1a; color: #888; border-top: 1px solid #333; font-size: 11px; }
        QSplitter::handle { background: #333; width: 4px; }
        QSplitter::handle:hover { background: #2d7dd2; }
        QDockWidget { color: #ccc; }
        QDockWidget::title { background: #252525; padding: 4px; border-bottom: 1px solid #333; font-size: 12px; font-weight: bold; }
        QScrollBar:vertical { background: #1e1e1e; width: 10px; }
        QScrollBar::handle:vertical { background: #444; border-radius: 5px; min-height: 20px; }
        QScrollBar::handle:vertical:hover { background: #555; }
        QScrollBar:horizontal { background: #1e1e1e; height: 10px; }
        QScrollBar::handle:horizontal { background: #444; border-radius: 5px; min-width: 20px; }
        QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; }
    )");
}

void MainWindow::setupToolBar() {
    auto *tb = addToolBar("Main");
    tb->setMovable(false);
    tb->setIconSize(QSize(24, 24));
    tb->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);

    struct ToolDef { QString icon; QString fallback; QString text; };
    QList<ToolDef> tools = {
        {"system-file-manager", "folder-open",           "Explore"},
        {"system-search",       "edit-find",             "Search"},
        {"appointment-new",     "x-office-calendar",     "Scheduler"},
        {"folder-sync",         "folder",                "Synchronize"},
        {"system-users",        "contact-new",           "Accounts"},
        {"preferences-system",  "configure",             "Options"},
    };

    auto makeAct = [&](const QString &iconName, const QString &fallback, const QString &text) -> QAction* {
        QIcon ic = QIcon::fromTheme(iconName);
        if (ic.isNull()) ic = QIcon::fromTheme(fallback);
        if (ic.isNull()) ic = style()->standardIcon(QStyle::SP_ComputerIcon);
        auto *act = new QAction(ic, text, this);
        tb->addAction(act);
        return act;
    };

    connect(makeAct("system-file-manager","folder-open","Explore"),   &QAction::triggered, this, &MainWindow::onRefreshSidebar);
    connect(makeAct("system-search","edit-find","Search"),            &QAction::triggered, this, &MainWindow::onSearch);
    connect(makeAct("appointment-new","x-office-calendar","Scheduler"),&QAction::triggered,this, &MainWindow::onScheduler);
    connect(makeAct("folder-sync","folder","Synchronize"),            &QAction::triggered, this, &MainWindow::onSynchronize);
    connect(makeAct("system-users","contact-new","Accounts"),         &QAction::triggered, this, &MainWindow::onAccounts);
    connect(makeAct("preferences-system","configure","Options"),      &QAction::triggered, this, &MainWindow::onOptions);

    tb->addSeparator();

    auto *viewAct = makeAct("view-list-details","folder","View");
    Q_UNUSED(viewAct);

    auto *helpAct = makeAct("help-about","help-browser","Help");
    connect(helpAct, &QAction::triggered, this, &MainWindow::onAbout);

    // Function key bar at bottom
    auto *fkBar = addToolBar("Function Keys");
    fkBar->setMovable(false);
    addToolBar(Qt::BottomToolBarArea, fkBar);
    fkBar->setStyleSheet("QToolBar { background: #1a1a1a; border-top: 1px solid #333; padding: 2px; spacing: 2px; } QToolButton { font-size: 11px; padding: 3px 10px; background: #2d2d2d; border: 1px solid #444; border-radius: 3px; color: #ccc; min-width: 70px; } QToolButton:hover { background: #3d3d3d; }");

    struct FkDef { QString label; void (MainWindow::*slot)(); };
    QList<FkDef> fkeys = {
        {"F2 Rename",  &MainWindow::onRenameF2},
        {"F5 Copy",    &MainWindow::onCopyF5},
        {"F6 Move",    &MainWindow::onMoveF6},
        {"F7 Mkdir",   &MainWindow::onNewFolderF7},
        {"Del Delete", &MainWindow::onDeleteDel},
    };
    for (const auto &fk : fkeys) {
        auto *btn = new QToolButton(fkBar);
        btn->setText(fk.label);
        fkBar->addWidget(btn);
        connect(btn, &QToolButton::clicked, this, fk.slot);
    }
}

void MainWindow::setupPanels() {
    m_mainSplitter = new QSplitter(Qt::Horizontal, this);
    m_mainSplitter->setHandleWidth(4);

    m_leftPanel = new TabbedPanel(m_backend, this);
    m_rightPanel = new TabbedPanel(m_backend, this);

    connect(m_leftPanel, &TabbedPanel::statusMessage, this, &MainWindow::onStatusMessage);
    connect(m_rightPanel, &TabbedPanel::statusMessage, this, &MainWindow::onStatusMessage);
    connect(m_leftPanel, &TabbedPanel::copyRequested, this, &MainWindow::onCopyRequested);
    connect(m_rightPanel, &TabbedPanel::copyRequested, this, &MainWindow::onCopyRequested);
    connect(m_leftPanel, &TabbedPanel::moveRequested, this, &MainWindow::onMoveRequested);
    connect(m_rightPanel, &TabbedPanel::moveRequested, this, &MainWindow::onMoveRequested);

    m_mainSplitter->addWidget(m_leftPanel);
    m_mainSplitter->addWidget(m_rightPanel);
    m_mainSplitter->setSizes({550, 550});

    setCentralWidget(m_mainSplitter);
}

void MainWindow::setupSidebar() {
    m_sidebarDock = new QDockWidget("Locations", this);
    m_sidebarDock->setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea);
    m_sidebarDock->setFeatures(QDockWidget::DockWidgetClosable | QDockWidget::DockWidgetMovable);

    m_sidebar = new QTreeWidget(this);
    m_sidebar->setHeaderHidden(true);
    m_sidebar->setRootIsDecorated(false);
    m_sidebar->setIndentation(12);
    m_sidebar->setAnimated(true);
    m_sidebar->setStyleSheet(R"(
        QTreeWidget { background: #161616; color: #ccc; border: none; font-size: 12px; }
        QTreeWidget::item { padding: 3px 4px; }
        QTreeWidget::item:selected { background: #2d5a8e; color: #fff; }
        QTreeWidget::item:hover { background: #2a3a4a; }
    )");

    connect(m_sidebar, &QTreeWidget::itemClicked, this, &MainWindow::onSidebarItemClicked);

    m_sidebarDock->setWidget(m_sidebar);
    addDockWidget(Qt::LeftDockWidgetArea, m_sidebarDock);
}

void MainWindow::setupTransferDock() {
    m_transferDock = new QDockWidget("Transfers", this);
    m_transferDock->setAllowedAreas(Qt::BottomDockWidgetArea | Qt::TopDockWidgetArea);
    m_transferDock->setFeatures(QDockWidget::DockWidgetClosable | QDockWidget::DockWidgetMovable | QDockWidget::DockWidgetFloatable);

    m_transferWidget = new TransferWidget(this);
    m_transferDock->setWidget(m_transferWidget);
    addDockWidget(Qt::BottomDockWidgetArea, m_transferDock);
    m_transferDock->setVisible(true);
    m_transferDock->resize(m_transferDock->width(), 160);
}

void MainWindow::setupStatusBar() {
    m_statusLabel = new QLabel("Ready", this);
    m_statusLabel->setStyleSheet("color: #aaa; padding: 0 8px;");
    statusBar()->addWidget(m_statusLabel, 1);

    m_rcloneVersionLabel = new QLabel("Checking rclone...", this);
    m_rcloneVersionLabel->setStyleSheet("color: #666; font-size: 11px; padding: 0 8px;");
    statusBar()->addPermanentWidget(m_rcloneVersionLabel);
}

void MainWindow::populateSidebar() {
    m_sidebar->clear();

    auto makeSection = [&](const QString &title) -> QTreeWidgetItem* {
        auto *item = new QTreeWidgetItem(m_sidebar);
        item->setText(0, title.toUpper());
        item->setData(0, Qt::UserRole, TypeSection);
        item->setFlags(item->flags() & ~Qt::ItemIsSelectable);
        QFont f = item->font(0);
        f.setBold(true);
        f.setPointSize(9);
        item->setFont(0, f);
        item->setForeground(0, QColor("#666"));
        item->setExpanded(true);
        return item;
    };

    auto makePlace = [&](QTreeWidgetItem *parent, const QString &name, const QString &path,
                         QStyle::StandardPixmap icon) -> QTreeWidgetItem* {
        auto *item = new QTreeWidgetItem(parent);
        item->setText(0, name);
        item->setData(0, Qt::UserRole, TypePlace);
        item->setData(0, Qt::UserRole + 1, path);
        item->setIcon(0, style()->standardIcon(icon));
        return item;
    };

    // Places
    auto *placesSection = makeSection("Places");
    makePlace(placesSection, "Home", QDir::homePath(), QStyle::SP_DirHomeIcon);
    makePlace(placesSection, "Desktop",
              QStandardPaths::writableLocation(QStandardPaths::DesktopLocation),
              QStyle::SP_DesktopIcon);
    makePlace(placesSection, "Documents",
              QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation),
              QStyle::SP_FileIcon);
    makePlace(placesSection, "Downloads",
              QStandardPaths::writableLocation(QStandardPaths::DownloadLocation),
              QStyle::SP_ArrowDown);
    makePlace(placesSection, "Root (/)", "/", QStyle::SP_DriveHDIcon);

    // Devices / Volumes
    auto *devSection = makeSection("Devices");
    for (const auto &vol : QStorageInfo::mountedVolumes()) {
        if (!vol.isValid()) continue;
        QString name = vol.displayName().isEmpty() ? vol.rootPath() : vol.displayName();
        QString path = vol.rootPath();
        auto *item = new QTreeWidgetItem(devSection);
        item->setText(0, name + " (" + path + ")");
        item->setData(0, Qt::UserRole, TypeDevice);
        item->setData(0, Qt::UserRole + 1, path);
        item->setIcon(0, style()->standardIcon(QStyle::SP_DriveHDIcon));
    }

    // Cloud accounts
    auto *cloudSection = makeSection("Cloud Accounts");

    // "Add account" item
    auto *addItem = new QTreeWidgetItem(cloudSection);
    addItem->setText(0, "+ Register Account");
    addItem->setData(0, Qt::UserRole, TypeSection);
    addItem->setData(0, Qt::UserRole + 1, "__ADD_ACCOUNT__");
    addItem->setForeground(0, QColor("#6af"));
    addItem->setIcon(0, style()->standardIcon(QStyle::SP_FileDialogNewFolder));

    for (const auto &acc : AccountManager::instance().accounts())
        addCloudAccountToSidebar(acc);
}

void MainWindow::addCloudAccountToSidebar(const CloudAccount &acc) {
    // Find cloud section
    for (int i = 0; i < m_sidebar->topLevelItemCount(); ++i) {
        auto *top = m_sidebar->topLevelItem(i);
        if (top->text(0) == "CLOUD ACCOUNTS") {
            auto *item = new QTreeWidgetItem(top);
            item->setText(0, acc.name);
            item->setData(0, Qt::UserRole, TypeCloud);
            item->setData(0, Qt::UserRole + 1, acc.remoteName + ":");
            item->setIcon(0, QIcon::fromTheme("folder-cloud", style()->standardIcon(QStyle::SP_DirIcon)));
            break;
        }
    }
}

void MainWindow::onSidebarItemClicked(QTreeWidgetItem *item, int) {
    int type = item->data(0, Qt::UserRole).toInt();
    QString path = item->data(0, Qt::UserRole + 1).toString();

    if (path == "__ADD_ACCOUNT__") {
        onAccounts();
        return;
    }

    if (type == TypePlace || type == TypeDevice || type == TypeCloud) {
        // Navigate focused panel
        auto *focused = qApp->focusWidget();
        TabbedPanel *target = m_leftPanel; // default

        // Determine which panel has focus
        if (m_rightPanel->isAncestorOf(focused)) target = m_rightPanel;

        if (target->currentPanel())
            target->currentPanel()->navigateTo(path);
        else
            target->addTab(path);
    }
}

void MainWindow::onSynchronize() {
    QString src = m_leftPanel->currentPath();
    QString dst = m_rightPanel->currentPath();
    auto *dlg = new SyncDialog(m_backend, src, dst, this);
    dlg->setAttribute(Qt::WA_DeleteOnClose);
    dlg->show();
}

void MainWindow::onScheduler() {
    auto *dlg = new SchedulerDialog(this);
    dlg->setAttribute(Qt::WA_DeleteOnClose);
    dlg->show();
}

void MainWindow::onAccounts() {
    auto *dlg = new AccountDialog(this);
    if (dlg->exec() == QDialog::Accepted) {
        CloudAccount acc = dlg->result();
        if (!acc.type.isEmpty()) {
            // Run rclone config create
            auto *proc = m_backend->createRemote(acc.remoteName, acc.type, acc.params, this);
            connect(proc, QOverload<int,QProcess::ExitStatus>::of(&QProcess::finished),
                    this, [this, acc, proc](int code, QProcess::ExitStatus) {
                if (code == 0) {
                    AccountManager::instance().addAccount(acc);
                    onStatusMessage("Account '" + acc.name + "' added.");
                } else {
                    QMessageBox::warning(this, "rclone error",
                        "Failed to create rclone remote:\n" + proc->readAllStandardError());
                }
                proc->deleteLater();
            });
        }
    }
    delete dlg;
}

void MainWindow::onOptions() {
    auto *dlg = new OptionsDialog(this);
    dlg->exec();
    delete dlg;
}

void MainWindow::onSearch() {
    // Use the path from the currently active panel as the default root
    QString startPath;
    auto *focused = qApp->focusWidget();
    TabbedPanel *active = m_rightPanel->isAncestorOf(focused) ? m_rightPanel : m_leftPanel;
    if (active->currentPanel())
        startPath = active->currentPanel()->currentPath();

    auto *dlg = new SearchDialog(m_backend, startPath, this);
    dlg->setAttribute(Qt::WA_DeleteOnClose);

    // When the user double-clicks a result, navigate the active panel there
    connect(dlg, &SearchDialog::navigateRequested, this, [this, active](const QString &path){
        if (active->currentPanel())
            active->currentPanel()->navigateTo(path);
        else
            active->addTab(path);
    });

    dlg->show();
}

void MainWindow::onAbout() {
    QMessageBox::about(this, "About Rclone Commander",
        "<h3>Rclone Commander</h3>"
        "<p>A dual-panel file manager with rclone backend.</p>"
        "<p>Inspired by Total Commander / Air Explorer.</p>"
        "<p><b>Backend:</b> rclone (" + RcloneBackend::version() + ")</p>"
        "<p><b>UI:</b> Qt6 / C++17</p>"
        "<br><p>Supports local files and 40+ cloud providers via rclone.</p>");
}

void MainWindow::onCopyF5() {
    auto *src = m_leftPanel->currentPanel();
    auto *dst = m_rightPanel->currentPanel();
    if (src && dst) src->copySelectedTo(dst->currentPath());
}

void MainWindow::onMoveF6() {
    auto *src = m_leftPanel->currentPanel();
    auto *dst = m_rightPanel->currentPanel();
    if (src && dst) src->moveSelectedTo(dst->currentPath());
}

void MainWindow::onNewFolderF7() {
    FileBrowserPanel *panel = activeFocusedPanel();
    if (panel) panel->onNewFolder();
}

void MainWindow::onDeleteDel() {
    FileBrowserPanel *panel = activeFocusedPanel();
    if (panel) panel->onDelete();
}

void MainWindow::onRenameF2() {
    FileBrowserPanel *panel = activeFocusedPanel();
    if (panel) panel->onRename();
}

void MainWindow::onAccountAdded(const CloudAccount &acc) {
    addCloudAccountToSidebar(acc);
    onStatusMessage("Account added: " + acc.name);
}

void MainWindow::onAccountRemoved(const QString &id) {
    Q_UNUSED(id);
    populateSidebar();
}

void MainWindow::onRefreshSidebar() {
    populateSidebar();
}

void MainWindow::onStatusMessage(const QString &msg) {
    m_statusLabel->setText(msg);
}

void MainWindow::onCopyRequested(const QList<RcloneFile> &files, const QString &srcBase, const QString &dstPath) {
    m_fileOps->copy(files, srcBase, dstPath);
    m_transferDock->setVisible(true);
}

void MainWindow::onMoveRequested(const QList<RcloneFile> &files, const QString &srcBase, const QString &dstPath) {
    m_fileOps->move(files, srcBase, dstPath);
    m_transferDock->setVisible(true);
}

void MainWindow::closeEvent(QCloseEvent *event) {
    saveWindowState();
    event->accept();
}

void MainWindow::keyPressEvent(QKeyEvent *event) {
    switch (event->key()) {
    case Qt::Key_F2: onRenameF2(); break;
    case Qt::Key_F5: onCopyF5(); break;
    case Qt::Key_F6: onMoveF6(); break;
    case Qt::Key_F7: onNewFolderF7(); break;
    case Qt::Key_Delete: onDeleteDel(); break;
    default: QMainWindow::keyPressEvent(event);
    }
}

FileBrowserPanel *MainWindow::activeFocusedPanel() const {
    QWidget *fw = qApp->focusWidget();
    // Walk up the parent chain looking for a FileBrowserPanel
    while (fw) {
        if (auto *p = qobject_cast<FileBrowserPanel*>(fw)) return p;
        fw = fw->parentWidget();
    }
    // Fall back to the left panel's current tab
    return m_leftPanel->currentPanel();
}

void MainWindow::saveWindowState() {
    QSettings s("RcloneCommander", "window");
    s.setValue("geometry", saveGeometry());
    s.setValue("state", saveState());
    s.setValue("splitter", m_mainSplitter->saveState());
}

void MainWindow::restoreWindowState() {
    QSettings s("RcloneCommander", "window");
    if (s.contains("geometry")) restoreGeometry(s.value("geometry").toByteArray());
    if (s.contains("state")) restoreState(s.value("state").toByteArray());
    if (s.contains("splitter")) m_mainSplitter->restoreState(s.value("splitter").toByteArray());
}
