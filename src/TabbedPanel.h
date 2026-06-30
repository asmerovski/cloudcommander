#pragma once
#include <QWidget>
#include <QTabWidget>
#include <QVBoxLayout>
#include <QToolButton>
#include "FileBrowserPanel.h"
#include "RcloneBackend.h"

class TabbedPanel : public QWidget {
    Q_OBJECT
public:
    explicit TabbedPanel(RcloneBackend *backend, QWidget *parent = nullptr);

    FileBrowserPanel* currentPanel() const;
    FileBrowserPanel* panel(int idx) const;
    int panelCount() const;

    void addTab(const QString &path = QString());
    void closeTab(int idx);

    QString currentPath() const;

signals:
    void currentPanelChanged(FileBrowserPanel *panel);
    void statusMessage(const QString &msg);
    void copyRequested(const QList<RcloneFile> &files, const QString &srcBase, const QString &dstPath);
    void moveRequested(const QList<RcloneFile> &files, const QString &srcBase, const QString &dstPath);

private slots:
    void onTabCloseRequested(int idx);
    void onCurrentChanged(int idx);
    void onAddTab();

private:
    RcloneBackend *m_backend;
    QTabWidget *m_tabs;
    QToolButton *m_addBtn;
};
