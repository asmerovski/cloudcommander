#pragma once
#include <QWidget>
#include <QTreeView>
#include <QStandardItemModel>
#include <QSortFilterProxyModel>
#include <QLineEdit>
#include <QComboBox>
#include <QLabel>
#include <QToolBar>
#include <QMenu>
#include <QVBoxLayout>
#include <QString>
#include <QList>
#include "RcloneBackend.h"
#include "BreadcrumbBar.h"

class FileBrowserPanel : public QWidget {
    Q_OBJECT
public:
    explicit FileBrowserPanel(RcloneBackend *backend, QWidget *parent = nullptr);

    QString currentPath() const { return m_currentPath; }
    QList<RcloneFile> selectedFiles() const;
    bool isCloudPath() const { return m_currentPath.contains(':'); }

    void navigateTo(const QString &path);
    void refresh();

    // Set panel title (shown in tab)
    QString title() const;

signals:
    void pathChanged(const QString &path);
    void statusMessage(const QString &msg);
    void copyRequested(const QList<RcloneFile> &files, const QString &srcBase, const QString &dstPath);
    void moveRequested(const QList<RcloneFile> &files, const QString &srcBase, const QString &dstPath);
    void titleChanged(const QString &title);

public slots:
    void copySelectedTo(const QString &dstPath);
    void moveSelectedTo(const QString &dstPath);

    // Exposed so MainWindow F-key bar can invoke them on the active panel
    void onNewFolder();
    void onDelete();
    void onRename();

private slots:
    void onItemActivated(const QModelIndex &idx);
    void onContextMenu(const QPoint &pos);
    void onRcloneFinished(int code);
    void onFilter(const QString &text);
    void onSelectionChanged();
    void onNavigateUp();
    void onHomeClicked();

private:
    void setupToolbar();
    void setupView();
    void populateFromFiles(const QList<RcloneFile> &files);
    void populateLocal(const QString &path);
    void addFileRow(const RcloneFile &f);
    QString formatSize(qint64 bytes) const;
    RcloneFile fileAtIndex(const QModelIndex &proxyIdx) const;

    RcloneBackend *m_backend;
    QString m_currentPath;
    QString m_filterText;

    QVBoxLayout *m_mainLayout;
    BreadcrumbBar *m_breadcrumb;
    QLineEdit *m_filterEdit;
    QTreeView *m_view;
    QStandardItemModel *m_model;
    QSortFilterProxyModel *m_proxy;
    QLabel *m_statusLabel;
    QToolBar *m_toolbar;

    QProcess *m_activeProcess = nullptr;
    QList<RcloneFile> m_files; // current directory listing

    // Column indices
    enum Col { ColName=0, ColSize, ColDate, ColType, ColCount };
};
