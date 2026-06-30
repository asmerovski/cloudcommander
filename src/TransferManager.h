#pragma once
#include <QWidget>
#include <QDockWidget>
#include <QTreeWidget>
#include <QProgressBar>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QProcess>
#include <QList>
#include <QString>
#include <QDateTime>

struct TransferJob {
    int id;
    QString description;
    QString src;
    QString dst;
    QProcess *process = nullptr;
    int progress = 0;
    QString status; // "running", "completed", "failed", "cancelled"
    QDateTime startTime;
    double speed = 0.0;
    QString eta;
};

class TransferWidget : public QWidget {
    Q_OBJECT
public:
    explicit TransferWidget(QWidget *parent = nullptr);

    int addTransfer(const QString &desc, const QString &src, const QString &dst, QProcess *proc);
    void updateProgress(int id, int percent, double speed, const QString &eta);
    void setStatus(int id, const QString &status);

signals:
    void allCompleted();

private slots:
    void onCancelSelected();
    void onClearCompleted();

private:
    QTreeWidget *m_tree;
    QLabel *m_summaryLabel;
    int m_nextId = 1;
    QList<TransferJob> m_jobs;

    QTreeWidgetItem* itemForId(int id) const;
    void updateSummary();
    QString formatSpeed(double bps) const;
};
