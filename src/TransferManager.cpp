#include "TransferManager.h"
#include <QPushButton>
#include <QHeaderView>
#include <QProgressBar>
#include <QApplication>
#include <QStyle>

TransferWidget::TransferWidget(QWidget *parent) : QWidget(parent) {
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(4, 4, 4, 4);
    layout->setSpacing(4);

    m_tree = new QTreeWidget(this);
    m_tree->setColumnCount(5);
    m_tree->setHeaderLabels({"Transfer", "Source", "Destination", "Progress", "Status"});
    m_tree->setRootIsDecorated(false);
    m_tree->setAlternatingRowColors(true);
    m_tree->header()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_tree->header()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_tree->header()->setSectionResizeMode(2, QHeaderView::Stretch);
    m_tree->header()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    m_tree->header()->setSectionResizeMode(4, QHeaderView::ResizeToContents);
    m_tree->setStyleSheet(R"(
        QTreeWidget {
            background: #1e1e1e;
            alternate-background-color: #232323;
            color: #ddd;
            border: none;
            font-size: 11px;
        }
        QTreeWidget::item:selected { background: #2d5a8e; }
        QHeaderView::section {
            background: #2d2d2d; color: #aaa;
            border: none; border-right: 1px solid #444;
            border-bottom: 1px solid #444; padding: 3px 6px;
        }
    )");
    layout->addWidget(m_tree, 1);

    // Bottom row
    auto *btnRow = new QHBoxLayout;
    m_summaryLabel = new QLabel("No transfers", this);
    m_summaryLabel->setStyleSheet("color: #aaa; font-size: 11px;");

    auto *cancelBtn = new QPushButton("Cancel Selected", this);
    cancelBtn->setFixedHeight(22);
    cancelBtn->setStyleSheet("QPushButton { background: #3a2020; color: #f88; border: 1px solid #644; border-radius: 3px; padding: 2px 8px; font-size: 11px; } QPushButton:hover { background: #4a2020; }");

    auto *clearBtn = new QPushButton("Clear Completed", this);
    clearBtn->setFixedHeight(22);
    clearBtn->setStyleSheet("QPushButton { background: #2d2d2d; color: #aaa; border: 1px solid #555; border-radius: 3px; padding: 2px 8px; font-size: 11px; } QPushButton:hover { background: #3d3d3d; }");

    btnRow->addWidget(m_summaryLabel);
    btnRow->addStretch();
    btnRow->addWidget(cancelBtn);
    btnRow->addWidget(clearBtn);
    layout->addLayout(btnRow);

    connect(cancelBtn, &QPushButton::clicked, this, &TransferWidget::onCancelSelected);
    connect(clearBtn, &QPushButton::clicked, this, &TransferWidget::onClearCompleted);
}

int TransferWidget::addTransfer(const QString &desc, const QString &src, const QString &dst, QProcess *proc) {
    int id = m_nextId++;

    TransferJob job;
    job.id = id;
    job.description = desc;
    job.src = src;
    job.dst = dst;
    job.process = proc;
    job.status = "running";
    job.startTime = QDateTime::currentDateTime();
    m_jobs.append(job);

    auto *item = new QTreeWidgetItem(m_tree);
    item->setText(0, desc);
    item->setText(1, src);
    item->setText(2, dst);
    item->setText(3, "0%");
    item->setText(4, "Running");
    item->setData(0, Qt::UserRole, id);

    // Inline progress bar
    auto *bar = new QProgressBar(m_tree);
    bar->setRange(0, 100);
    bar->setValue(0);
    bar->setTextVisible(true);
    bar->setFixedHeight(16);
    bar->setStyleSheet("QProgressBar { background: #2d2d2d; border: 1px solid #444; border-radius: 2px; color: #fff; font-size: 10px; } QProgressBar::chunk { background: #2d7dd2; border-radius: 2px; }");
    m_tree->setItemWidget(item, 3, bar);

    updateSummary();
    return id;
}

void TransferWidget::updateProgress(int id, int percent, double speed, const QString &eta) {
    for (int i = 0; i < m_tree->topLevelItemCount(); ++i) {
        auto *item = m_tree->topLevelItem(i);
        if (item->data(0, Qt::UserRole).toInt() == id) {
            auto *bar = qobject_cast<QProgressBar*>(m_tree->itemWidget(item, 3));
            if (bar) bar->setValue(percent);
            QString speedStr;
            if (speed > 0) {
                if (speed > 1024*1024) speedStr = QString(" @ %1 MB/s").arg(speed/1024/1024, 0, 'f', 1);
                else speedStr = QString(" @ %1 KB/s").arg(speed/1024, 0, 'f', 0);
            }
            item->setText(4, "Running" + speedStr + (eta.isEmpty() ? "" : " ETA:" + eta));
            break;
        }
    }

    for (auto &j : m_jobs)
        if (j.id == id) { j.progress = percent; j.speed = speed; j.eta = eta; break; }
}

void TransferWidget::setStatus(int id, const QString &status) {
    for (int i = 0; i < m_tree->topLevelItemCount(); ++i) {
        auto *item = m_tree->topLevelItem(i);
        if (item->data(0, Qt::UserRole).toInt() == id) {
            if (status == "completed") {
                auto *bar = qobject_cast<QProgressBar*>(m_tree->itemWidget(item, 3));
                if (bar) { bar->setValue(100); bar->setStyleSheet("QProgressBar { background: #2d2d2d; border: 1px solid #444; border-radius: 2px; color: #fff; font-size: 10px; } QProgressBar::chunk { background: #2d8d2d; border-radius: 2px; }"); }
                item->setText(4, "Completed");
                item->setForeground(4, QColor("#6f6"));
            } else if (status == "failed") {
                item->setText(4, "Failed");
                item->setForeground(4, QColor("#f66"));
            } else if (status == "cancelled") {
                item->setText(4, "Cancelled");
                item->setForeground(4, QColor("#fa0"));
            }
            break;
        }
    }
    for (auto &j : m_jobs)
        if (j.id == id) { j.status = status; break; }

    updateSummary();
}

QTreeWidgetItem* TransferWidget::itemForId(int id) const {
    for (int i = 0; i < m_tree->topLevelItemCount(); ++i) {
        auto *item = m_tree->topLevelItem(i);
        if (item->data(0, Qt::UserRole).toInt() == id) return item;
    }
    return nullptr;
}

void TransferWidget::onCancelSelected() {
    for (auto *item : m_tree->selectedItems()) {
        int id = item->data(0, Qt::UserRole).toInt();
        for (auto &j : m_jobs) {
            if (j.id == id && j.process && j.status == "running") {
                j.process->kill();
                setStatus(id, "cancelled");
                break;
            }
        }
    }
}

void TransferWidget::onClearCompleted() {
    QList<QTreeWidgetItem*> toRemove;
    for (int i = 0; i < m_tree->topLevelItemCount(); ++i) {
        auto *item = m_tree->topLevelItem(i);
        int id = item->data(0, Qt::UserRole).toInt();
        for (const auto &j : m_jobs) {
            if (j.id == id && (j.status == "completed" || j.status == "failed" || j.status == "cancelled"))
                toRemove.append(item);
        }
    }
    for (auto *item : toRemove)
        delete item;

    m_jobs.removeIf([](const TransferJob &j){
        return j.status == "completed" || j.status == "failed" || j.status == "cancelled";
    });
    updateSummary();
}

void TransferWidget::updateSummary() {
    int running = 0, completed = 0, failed = 0;
    for (const auto &j : m_jobs) {
        if (j.status == "running") running++;
        else if (j.status == "completed") completed++;
        else if (j.status == "failed") failed++;
    }
    m_summaryLabel->setText(QString("Running: %1  Completed: %2  Failed: %3").arg(running).arg(completed).arg(failed));

    if (running == 0 && (completed + failed) > 0)
        emit allCompleted();
}

QString TransferWidget::formatSpeed(double bps) const {
    if (bps > 1024*1024) return QString("%1 MB/s").arg(bps/1024/1024, 0, 'f', 1);
    if (bps > 1024) return QString("%1 KB/s").arg(bps/1024, 0, 'f', 0);
    return QString("%1 B/s").arg(int(bps));
}
