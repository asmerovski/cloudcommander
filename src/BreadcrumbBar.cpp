#include "BreadcrumbBar.h"
#include <QToolButton>
#include <QStackedWidget>
#include <QApplication>
#include <QStyle>
#include <QLabel>
#include <QDebug>

BreadcrumbBar::BreadcrumbBar(QWidget *parent) : QWidget(parent) {
    setFixedHeight(32);
    auto *outerLayout = new QHBoxLayout(this);
    outerLayout->setContentsMargins(2, 2, 2, 2);
    outerLayout->setSpacing(2);

    // Back/forward buttons
    auto *backBtn = new QToolButton(this);
    backBtn->setIcon(QIcon::fromTheme("go-previous", style()->standardIcon(QStyle::SP_ArrowLeft)));
    backBtn->setFixedSize(24, 24);
    outerLayout->addWidget(backBtn);

    auto *fwdBtn = new QToolButton(this);
    fwdBtn->setIcon(QIcon::fromTheme("go-next", style()->standardIcon(QStyle::SP_ArrowRight)));
    fwdBtn->setFixedSize(24, 24);
    outerLayout->addWidget(fwdBtn);

    // Crumb area
    m_crumbWidget = new QWidget(this);
    m_layout = new QHBoxLayout(m_crumbWidget);
    m_layout->setContentsMargins(4, 0, 4, 0);
    m_layout->setSpacing(0);
    m_layout->addStretch();

    // Address bar (hidden by default)
    m_addressEdit = new QLineEdit(this);
    m_addressEdit->hide();
    connect(m_addressEdit, &QLineEdit::returnPressed, this, &BreadcrumbBar::onAddressEditFinished);
    connect(m_addressEdit, &QLineEdit::editingFinished, this, [this](){
        if (!m_editMode) return;
        m_editMode = false;
        m_crumbWidget->show();
        m_addressEdit->hide();
    });

    // Stack: crumbs or edit
    outerLayout->addWidget(m_crumbWidget, 1);
    outerLayout->addWidget(m_addressEdit, 1);

    // Edit toggle
    m_editBtn = new QToolButton(this);
    m_editBtn->setIcon(QIcon::fromTheme("go-jump", style()->standardIcon(QStyle::SP_FileIcon)));
    m_editBtn->setFixedSize(24, 24);
    m_editBtn->setCheckable(true);
    connect(m_editBtn, &QToolButton::clicked, this, &BreadcrumbBar::toggleEdit);
    outerLayout->addWidget(m_editBtn);

    // Refresh
    m_refreshBtn = new QPushButton(this);
    m_refreshBtn->setIcon(QIcon::fromTheme("view-refresh", style()->standardIcon(QStyle::SP_BrowserReload)));
    m_refreshBtn->setFixedSize(24, 24);
    m_refreshBtn->setFlat(true);
    connect(m_refreshBtn, &QPushButton::clicked, this, &BreadcrumbBar::refreshRequested);
    outerLayout->addWidget(m_refreshBtn);

    setStyleSheet(R"(
        BreadcrumbBar {
            background: #2d2d2d;
            border: 1px solid #555;
            border-radius: 3px;
        }
        QToolButton, QPushButton {
            background: transparent;
            border: none;
            color: #ccc;
            border-radius: 3px;
        }
        QToolButton:hover, QPushButton:hover {
            background: #444;
        }
        QLineEdit {
            background: #1e1e1e;
            border: 1px solid #666;
            color: #eee;
            padding: 2px 4px;
            border-radius: 2px;
        }
    )");
}

void BreadcrumbBar::setPath(const QString &path) {
    m_path = path;
    m_addressEdit->setText(path);
    rebuild();
}

QStringList BreadcrumbBar::segments() const {
    if (m_path.isEmpty()) return {};
    // Handle rclone remote paths like "remote:path/to/dir"
    QStringList segs;
    if (m_path.contains(':')) {
        // Cloud path
        int colon = m_path.indexOf(':');
        segs << m_path.left(colon + 1); // "remote:"
        QString rest = m_path.mid(colon + 1);
        if (!rest.isEmpty()) {
            for (auto &s : rest.split('/', Qt::SkipEmptyParts))
                segs << s;
        }
    } else {
        // Local path
        segs << "/";
        for (auto &s : m_path.split('/', Qt::SkipEmptyParts))
            segs << s;
    }
    return segs;
}

void BreadcrumbBar::rebuild() {
    // Clear existing buttons
    QLayoutItem *item;
    while ((item = m_layout->takeAt(0)) != nullptr) {
        if (item->widget()) item->widget()->deleteLater();
        delete item;
    }

    QStringList segs = segments();
    for (int i = 0; i < segs.size(); ++i) {
        if (i > 0) {
            auto *sep = new QLabel("›", m_crumbWidget);
            sep->setStyleSheet("color: #666; margin: 0 2px;");
            m_layout->addWidget(sep);
        }

        auto *btn = new QToolButton(m_crumbWidget);
        btn->setText(segs[i]);
        btn->setStyleSheet(R"(
            QToolButton {
                color: #ccc;
                background: transparent;
                border: none;
                padding: 2px 4px;
                border-radius: 3px;
                font-size: 12px;
            }
            QToolButton:hover { background: #444; color: #fff; }
        )");

        // Build full path up to this segment
        QString fullPath;
        if (!segs.isEmpty() && segs[0].endsWith(':')) {
            // Cloud
            fullPath = segs[0];
            for (int j = 1; j <= i && j < segs.size(); ++j)
                fullPath += (j == 1 ? "" : "/") + segs[j];
        } else {
            // Local
            if (i == 0) fullPath = "/";
            else {
                fullPath = "/" + segs.mid(1, i).join('/');
            }
        }

        btn->setProperty("targetPath", fullPath);
        connect(btn, &QToolButton::clicked, this, &BreadcrumbBar::onSegmentClicked);
        m_layout->addWidget(btn);
    }
    m_layout->addStretch();
}

void BreadcrumbBar::onSegmentClicked() {
    auto *btn = qobject_cast<QToolButton*>(sender());
    if (!btn) return;
    QString path = btn->property("targetPath").toString();
    if (!path.isEmpty()) {
        m_path = path;
        rebuild();
        emit pathChanged(path);
    }
}

void BreadcrumbBar::onAddressEditFinished() {
    QString newPath = m_addressEdit->text().trimmed();
    if (!newPath.isEmpty() && newPath != m_path) {
        m_path = newPath;
        rebuild();
        emit pathChanged(newPath);
    }
    m_editMode = false;
    m_crumbWidget->show();
    m_addressEdit->hide();
    m_editBtn->setChecked(false);
}

void BreadcrumbBar::toggleEdit() {
    m_editMode = !m_editMode;
    if (m_editMode) {
        m_crumbWidget->hide();
        m_addressEdit->setText(m_path);
        m_addressEdit->show();
        m_addressEdit->setFocus();
        m_addressEdit->selectAll();
    } else {
        m_addressEdit->hide();
        m_crumbWidget->show();
    }
}
