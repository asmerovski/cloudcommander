#pragma once
#include <QDialog>
#include <QListWidget>
#include <QLineEdit>
#include <QComboBox>
#include <QCheckBox>
#include <QSpinBox>
#include <QLabel>
#include <QPushButton>
#include <QGroupBox>
#include <QDateTimeEdit>
#include <QSettings>
#include <QList>

struct ScheduledTask {
    QString id;
    QString name;
    QString operation;   // "sync" or "copy"
    QString srcAccount;
    QString srcPath;
    QString dstAccount;
    QString dstPath;

    // Schedule
    QString scheduleType; // "daily", "weekly", "hourly", "once"
    int scheduleHour = 1;
    int scheduleMinute = 0;
    int scheduleDay = 1; // day of week for weekly (0=Mon)

    // Options
    bool overwrite = true;
    bool encrypt = false;
    bool bwLimit = false;
    int bwLimitKB = 700;
    bool enabled = true;
    QString priority = "Below Normal"; // task priority
    bool enableLog = true;
    QString logFile;
    bool sendEmail = false;
    QString preCommand;

    QString scheduleDescription() const;
};

class SchedulerDialog : public QDialog {
    Q_OBJECT
public:
    explicit SchedulerDialog(QWidget *parent = nullptr);

private slots:
    void onNewTask();
    void onDeleteTask();
    void onRunNow();
    void onTaskSelected(int row);
    void onSave();

private:
    void setupUI();
    void loadTasks();
    void saveTasks();
    void populateTaskList();
    void populateForm(const ScheduledTask &task);
    ScheduledTask formToTask() const;

    QListWidget *m_taskList;
    QLineEdit *m_nameEdit;
    QComboBox *m_operationCombo;
    QLineEdit *m_srcEdit;
    QLineEdit *m_dstEdit;
    QComboBox *m_schedTypeCombo;
    QSpinBox *m_hourSpin;
    QSpinBox *m_minuteSpin;
    QCheckBox *m_overwriteChk;
    QCheckBox *m_encryptChk;
    QCheckBox *m_bwChk;
    QSpinBox *m_bwSpin;
    QCheckBox *m_enabledChk;
    QComboBox *m_priorityCombo;
    QLineEdit *m_preCommandEdit;
    QCheckBox *m_enableLogChk;
    QLineEdit *m_logFileEdit;
    QCheckBox *m_emailChk;

    QList<ScheduledTask> m_tasks;
    int m_selectedIndex = -1;
};
