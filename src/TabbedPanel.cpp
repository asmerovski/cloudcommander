#include "TabbedPanel.h"
#include <QDir>
#include <QApplication>
#include <QStyle>

TabbedPanel::TabbedPanel(RcloneBackend *backend, QWidget *parent)
    : QWidget(parent), m_backend(backend)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    m_tabs = new QTabWidget(this);
    m_tabs->setTabsClosable(true);
    m_tabs->setMovable(true);
    m_tabs->setDocumentMode(true);
    m_tabs->setStyleSheet(R"(
        QTabWidget::pane {
            border: none;
            border-top: 1px solid #333;
        }
        QTabBar::tab {
            background: #2d2d2d;
            color: #aaa;
            border: 1px solid #444;
            border-bottom: none;
            padding: 4px 12px;
            margin-right: 2px;
            border-radius: 3px 3px 0 0;
            font-size: 12px;
            min-width: 80px;
        }
        QTabBar::tab:selected {
            background: #1e1e1e;
            color: #fff;
            border-bottom: 1px solid #1e1e1e;
        }
        QTabBar::tab:hover:!selected {
            background: #3a3a3a;
            color: #ddd;
        }
        QTabBar::close-button {
            image: url(none);
            subcontrol-position: right;
        }
    )");

    // "+" button in tab bar corner
    m_addBtn = new QToolButton(this);
    m_addBtn->setText("+");
    m_addBtn->setToolTip("New Tab");
    m_addBtn->setFixedSize(24, 22);
    m_addBtn->setStyleSheet("QToolButton { color: #aaa; background: #2d2d2d; border: 1px solid #444; border-radius: 3px; font-size: 14px; } QToolButton:hover { color: #fff; background: #444; }");
    m_tabs->setCornerWidget(m_addBtn, Qt::TopRightCorner);

    layout->addWidget(m_tabs);

    connect(m_tabs, &QTabWidget::tabCloseRequested, this, &TabbedPanel::onTabCloseRequested);
    connect(m_tabs, &QTabWidget::currentChanged, this, &TabbedPanel::onCurrentChanged);
    connect(m_addBtn, &QToolButton::clicked, this, &TabbedPanel::onAddTab);

    // Start with one tab at home
    addTab(QDir::homePath());
}

void TabbedPanel::addTab(const QString &path) {
    auto *panel = new FileBrowserPanel(m_backend, this);

    connect(panel, &FileBrowserPanel::statusMessage, this, &TabbedPanel::statusMessage);
    connect(panel, &FileBrowserPanel::titleChanged, this, [this, panel](const QString &title) {
        int idx = m_tabs->indexOf(panel);
        if (idx >= 0) m_tabs->setTabText(idx, title);
    });
    connect(panel, &FileBrowserPanel::copyRequested, this, &TabbedPanel::copyRequested);
    connect(panel, &FileBrowserPanel::moveRequested, this, &TabbedPanel::moveRequested);

    int idx = m_tabs->addTab(panel, "...");
    m_tabs->setCurrentIndex(idx);

    if (!path.isEmpty())
        panel->navigateTo(path);
}

void TabbedPanel::closeTab(int idx) {
    if (m_tabs->count() <= 1) return; // keep at least one
    auto *w = m_tabs->widget(idx);
    m_tabs->removeTab(idx);
    w->deleteLater();
}

void TabbedPanel::onTabCloseRequested(int idx) {
    closeTab(idx);
}

void TabbedPanel::onCurrentChanged(int /*idx*/) {
    emit currentPanelChanged(currentPanel());
}

void TabbedPanel::onAddTab() {
    QString path = currentPanel() ? currentPanel()->currentPath() : QDir::homePath();
    addTab(path);
}

FileBrowserPanel* TabbedPanel::currentPanel() const {
    return qobject_cast<FileBrowserPanel*>(m_tabs->currentWidget());
}

FileBrowserPanel* TabbedPanel::panel(int idx) const {
    return qobject_cast<FileBrowserPanel*>(m_tabs->widget(idx));
}

int TabbedPanel::panelCount() const {
    return m_tabs->count();
}

QString TabbedPanel::currentPath() const {
    auto *p = currentPanel();
    return p ? p->currentPath() : QString();
}
