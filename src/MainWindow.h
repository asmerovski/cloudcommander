#pragma once
#include <QMainWindow>
#include <QSplitter>
#include <QDockWidget>
#include <QToolBar>
#include <QStatusBar>
#include <QLabel>
#include <QTreeWidget>
#include <QProcess>
#include "TabbedPanel.h"
#include "RcloneBackend.h"
#include "AccountManager.h"
#include "TransferManager.h"
#include "FileOperations.h"

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

protected:
    void closeEvent(QCloseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private slots:
    void onSynchronize();
    void onScheduler();
    void onAccounts();
    void onOptions();
    void onSearch();
    void onAbout();

    void onCopyF5();
    void onMoveF6();
    void onNewFolderF7();
    void onDeleteDel();
    void onRenameF2();

    void onSidebarItemClicked(QTreeWidgetItem *item, int col);
    void onAccountAdded(const CloudAccount &acc);
    void onAccountRemoved(const QString &id);
    void onRefreshSidebar();

    void onStatusMessage(const QString &msg);
    void onCopyRequested(const QList<RcloneFile> &files, const QString &srcBase, const QString &dstPath);
    void onMoveRequested(const QList<RcloneFile> &files, const QString &srcBase, const QString &dstPath);

private:
    void setupToolBar();
    void setupPanels();
    void setupSidebar();
    void setupTransferDock();
    void setupStatusBar();
    void applyTheme();
    void populateSidebar();
    void addCloudAccountToSidebar(const CloudAccount &acc);
    void saveWindowState();
    void restoreWindowState();
    FileBrowserPanel *activeFocusedPanel() const;

    RcloneBackend *m_backend;
    TabbedPanel *m_leftPanel;
    TabbedPanel *m_rightPanel;
    QSplitter *m_mainSplitter;

    QDockWidget *m_sidebarDock;
    QTreeWidget *m_sidebar;

    QDockWidget *m_transferDock;
    TransferWidget *m_transferWidget;

    FileOperations *m_fileOps;

    QLabel *m_statusLabel;
    QLabel *m_rcloneVersionLabel;

    // Sidebar tree item types
    enum SidebarItemType {
        TypeSection = 0,
        TypePlace,
        TypeDevice,
        TypeCloud
    };
};
