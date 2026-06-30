#include "SchedulerDialog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QSplitter>
#include <QGroupBox>
#include <QScrollArea>
#include <QFileDialog>
#include <QMessageBox>
#include <QUuid>
#include <QStandardPaths>
#include <QDir>

QString ScheduledTask::scheduleDescription() const {
    if (scheduleType == "daily")
        return QString("At %1:%2 every day").arg(scheduleHour, 2, 10, QChar('0')).arg(scheduleMinute, 2, 10, QChar('0'));
    if (scheduleType == "weekly") {
        QStringList days = {"Monday","Tuesday","Wednesday","Thursday","Friday","Saturday","Sunday"};
        return QString("Every %1 at %2:%3").arg(days.value(scheduleDay))
            .arg(scheduleHour, 2, 10, QChar('0')).arg(scheduleMinute, 2, 10, QChar('0'));
    }
    if (scheduleType == "hourly") return QString("Every hour at :%1").arg(scheduleMinute, 2, 10, QChar('0'));
    return scheduleType;
}

SchedulerDialog::SchedulerDialog(QWidget *parent) : QDialog(parent) {
    setWindowTitle("Task Scheduler");
    setMinimumSize(900, 620);
    setupUI();
    loadTasks();
    populateTaskList();
}

void SchedulerDialog::setupUI() {
    setStyleSheet(R"(
        QDialog { background: #1e1e1e; color: #ddd; }
        QGroupBox { border: 1px solid #444; border-radius: 4px; margin-top: 10px; color: #bbb; padding: 10px; }
        QGroupBox::title { subcontrol-origin: margin; subcontrol-position: top left; padding: 0 4px; }
        QLineEdit, QComboBox, QSpinBox { background: #2a2a2a; border: 1px solid #555; color: #eee; padding: 3px; border-radius: 3px; }
        QCheckBox { color: #ccc; }
        QLabel { color: #ccc; }
        QPushButton { background: #2d2d2d; color: #ccc; border: 1px solid #555; border-radius: 4px; padding: 5px 12px; }
        QPushButton:hover { background: #3d3d3d; }
        QListWidget { background: #1a1a1a; color: #ddd; border: 1px solid #444; }
        QListWidget::item:selected { background: #2d5a8e; }
        QListWidget::item:hover { background: #2a3a4a; }
        QScrollArea { border: none; }
    )");

    auto *mainLayout = new QHBoxLayout(this);
    mainLayout->setSpacing(8);

    // Left: task list + buttons
    auto *leftWidget = new QWidget(this);
    leftWidget->setFixedWidth(200);
    auto *leftLayout = new QVBoxLayout(leftWidget);
    leftLayout->setContentsMargins(0,0,0,0);

    auto *listLabel = new QLabel("Scheduled Tasks", leftWidget);
    listLabel->setStyleSheet("font-size: 12px; font-weight: bold; color: #aaa; padding: 4px 0;");
    leftLayout->addWidget(listLabel);

    m_taskList = new QListWidget(leftWidget);
    leftLayout->addWidget(m_taskList, 1);

    auto *newBtn = new QPushButton("New Task", leftWidget);
    newBtn->setStyleSheet("QPushButton { background: #1a4c1a; color: #fff; border: 1px solid #2a6a2a; } QPushButton:hover { background: #226622; }");
    auto *delBtn = new QPushButton("Delete", leftWidget);
    auto *runBtn = new QPushButton("Run Now", leftWidget);
    runBtn->setStyleSheet("QPushButton { background: #1a3c5c; color: #fff; border: 1px solid #2a5a8a; } QPushButton:hover { background: #225577; }");

    leftLayout->addWidget(newBtn);
    leftLayout->addWidget(runBtn);
    leftLayout->addWidget(delBtn);
    mainLayout->addWidget(leftWidget);

    connect(newBtn, &QPushButton::clicked, this, &SchedulerDialog::onNewTask);
    connect(delBtn, &QPushButton::clicked, this, &SchedulerDialog::onDeleteTask);
    connect(runBtn, &QPushButton::clicked, this, &SchedulerDialog::onRunNow);
    connect(m_taskList, &QListWidget::currentRowChanged, this, &SchedulerDialog::onTaskSelected);

    // Right: form in scrollarea
    auto *scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    auto *formWidget = new QWidget;
    auto *formLayout = new QVBoxLayout(formWidget);
    formLayout->setSpacing(10);

    // Basic config
    auto *basicGroup = new QGroupBox("Configuration", formWidget);
    auto *basicForm = new QFormLayout(basicGroup);

    m_nameEdit = new QLineEdit(basicGroup);
    m_operationCombo = new QComboBox(basicGroup);
    m_operationCombo->addItems({"Copy", "Sync"});

    auto *nameOpRow = new QHBoxLayout;
    nameOpRow->addWidget(m_nameEdit, 2);
    nameOpRow->addWidget(new QLabel("Operation:"), 0);
    nameOpRow->addWidget(m_operationCombo, 1);
    basicForm->addRow("Name:", nameOpRow);

    // Params
    auto *paramsGroup = new QGroupBox("Parameters", formWidget);
    auto *paramsForm = new QFormLayout(paramsGroup);

    auto *srcRow = new QHBoxLayout;
    m_srcEdit = new QLineEdit(paramsGroup);
    auto *srcBrowse = new QPushButton("Browse...", paramsGroup);
    srcBrowse->setFixedWidth(80);
    srcRow->addWidget(m_srcEdit);
    srcRow->addWidget(srcBrowse);
    paramsForm->addRow("Source:", srcRow);

    auto *dstRow = new QHBoxLayout;
    m_dstEdit = new QLineEdit(paramsGroup);
    auto *dstBrowse = new QPushButton("Browse...", paramsGroup);
    dstBrowse->setFixedWidth(80);
    dstRow->addWidget(m_dstEdit);
    dstRow->addWidget(dstBrowse);
    paramsForm->addRow("Destination:", dstRow);

    m_overwriteChk = new QCheckBox("Overwrite file if it exists", paramsGroup);
    m_overwriteChk->setChecked(true);
    m_encryptChk = new QCheckBox("Encrypt Uploads", paramsGroup);
    auto *chkRow1 = new QHBoxLayout;
    chkRow1->addWidget(m_overwriteChk);
    chkRow1->addWidget(m_encryptChk);
    chkRow1->addStretch();
    paramsForm->addRow("", chkRow1);

    m_bwChk = new QCheckBox("Enable Bandwidth Limit", paramsGroup);
    m_bwSpin = new QSpinBox(paramsGroup);
    m_bwSpin->setRange(0, 100000);
    m_bwSpin->setSuffix(" KB/s");
    m_bwSpin->setValue(700);
    m_bwSpin->setEnabled(false);
    auto *bwEdit = new QPushButton("Edit...", paramsGroup);
    bwEdit->setFixedWidth(60);
    auto *bwRow = new QHBoxLayout;
    bwRow->addWidget(m_bwChk);
    bwRow->addWidget(m_bwSpin);
    bwRow->addWidget(bwEdit);
    bwRow->addStretch();
    paramsForm->addRow("", bwRow);
    connect(m_bwChk, &QCheckBox::toggled, m_bwSpin, &QSpinBox::setEnabled);

    connect(srcBrowse, &QPushButton::clicked, this, [this](){
        QString d = QFileDialog::getExistingDirectory(this, "Source", m_srcEdit->text());
        if (!d.isEmpty()) m_srcEdit->setText(d);
    });
    connect(dstBrowse, &QPushButton::clicked, this, [this](){
        QString d = QFileDialog::getExistingDirectory(this, "Destination", m_dstEdit->text());
        if (!d.isEmpty()) m_dstEdit->setText(d);
    });

    // Schedule
    auto *schedGroup = new QGroupBox("Schedule", formWidget);
    auto *schedLayout = new QVBoxLayout(schedGroup);

    m_schedTypeCombo = new QComboBox(schedGroup);
    m_schedTypeCombo->addItems({"Daily", "Weekly", "Hourly"});
    auto *schedTypeRow = new QHBoxLayout;
    schedTypeRow->addWidget(new QLabel("Type:"));
    schedTypeRow->addWidget(m_schedTypeCombo);
    schedTypeRow->addStretch();
    schedLayout->addLayout(schedTypeRow);

    auto *timeRow = new QHBoxLayout;
    timeRow->addWidget(new QLabel("At:"));
    m_hourSpin = new QSpinBox(schedGroup);
    m_hourSpin->setRange(0, 23);
    m_hourSpin->setValue(1);
    m_hourSpin->setPrefix(""); m_hourSpin->setSuffix(":00");
    m_minuteSpin = new QSpinBox(schedGroup);
    m_minuteSpin->setRange(0, 59);
    m_minuteSpin->setValue(0);
    timeRow->addWidget(m_hourSpin);
    timeRow->addWidget(new QLabel("h"));
    timeRow->addWidget(m_minuteSpin);
    timeRow->addWidget(new QLabel("min"));
    timeRow->addStretch();
    schedLayout->addLayout(timeRow);

    // Priority / user
    auto *runGroup = new QGroupBox("Run Options", formWidget);
    auto *runLayout = new QFormLayout(runGroup);

    m_enabledChk = new QCheckBox("Enabled", runGroup);
    m_enabledChk->setChecked(true);
    m_priorityCombo = new QComboBox(runGroup);
    m_priorityCombo->addItems({"Normal", "Below Normal", "Low", "High"});
    m_priorityCombo->setCurrentIndex(1);
    auto *enPriRow = new QHBoxLayout;
    enPriRow->addWidget(m_enabledChk);
    enPriRow->addWidget(new QLabel("Task Priority:"));
    enPriRow->addWidget(m_priorityCombo);
    enPriRow->addStretch();
    runLayout->addRow("", enPriRow);

    m_preCommandEdit = new QLineEdit(runGroup);
    auto *preRow = new QHBoxLayout;
    preRow->addWidget(m_preCommandEdit);
    auto *preEdit = new QPushButton("Edit...", runGroup);
    preEdit->setFixedWidth(60);
    preRow->addWidget(preEdit);
    runLayout->addRow("Run command before task:", preRow);

    // Log
    auto *logGroup = new QGroupBox("Log to file", formWidget);
    auto *logLayout = new QFormLayout(logGroup);

    m_enableLogChk = new QCheckBox("Enable Log", logGroup);
    m_enableLogChk->setChecked(true);
    logLayout->addRow("", m_enableLogChk);

    m_logFileEdit = new QLineEdit(logGroup);
    QString defaultLog = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
                         + "/Logs/ScheduledTasksLog-{DATE}.txt";
    m_logFileEdit->setText(defaultLog);
    auto *logBrowse = new QPushButton("Browse...", logGroup);
    logBrowse->setFixedWidth(80);
    auto *logRow = new QHBoxLayout;
    logRow->addWidget(m_logFileEdit);
    logRow->addWidget(logBrowse);
    logLayout->addRow("Log File:", logRow);

    auto *logHint = new QLabel("To have one log file for each day you can include the text {DATE} in the file name", logGroup);
    logHint->setStyleSheet("color: #888; font-size: 10px;");
    logHint->setWordWrap(true);
    logLayout->addRow("", logHint);

    m_emailChk = new QCheckBox("Send a notification email with the operation result", logGroup);
    logLayout->addRow("", m_emailChk);

    connect(logBrowse, &QPushButton::clicked, this, [this](){
        QString f = QFileDialog::getSaveFileName(this, "Log File", m_logFileEdit->text(), "Text (*.txt)");
        if (!f.isEmpty()) m_logFileEdit->setText(f);
    });

    // Assemble form
    formLayout->addWidget(basicGroup);
    formLayout->addWidget(paramsGroup);
    formLayout->addWidget(schedGroup);
    formLayout->addWidget(runGroup);
    formLayout->addWidget(logGroup);

    // Bottom buttons
    auto *btnRow = new QHBoxLayout;
    auto *saveBtn = new QPushButton("OK", formWidget);
    saveBtn->setStyleSheet("QPushButton { background: #1a4c1a; color: #fff; border: 1px solid #2a6a2a; padding: 6px 20px; } QPushButton:hover { background: #226622; }");
    auto *cancelBtn = new QPushButton("Cancel", formWidget);
    cancelBtn->setStyleSheet("QPushButton { padding: 6px 20px; }");
    btnRow->addStretch();
    btnRow->addWidget(saveBtn);
    btnRow->addWidget(cancelBtn);
    formLayout->addLayout(btnRow);
    formLayout->addStretch();

    connect(saveBtn, &QPushButton::clicked, this, &SchedulerDialog::onSave);
    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);

    scroll->setWidget(formWidget);
    mainLayout->addWidget(scroll, 1);
}

void SchedulerDialog::loadTasks() {
    QSettings s("RcloneCommander", "scheduler");
    int count = s.beginReadArray("tasks");
    m_tasks.clear();
    for (int i = 0; i < count; ++i) {
        s.setArrayIndex(i);
        ScheduledTask t;
        t.id = s.value("id").toString();
        t.name = s.value("name").toString();
        t.operation = s.value("operation").toString();
        t.srcPath = s.value("srcPath").toString();
        t.dstPath = s.value("dstPath").toString();
        t.scheduleType = s.value("scheduleType", "daily").toString();
        t.scheduleHour = s.value("scheduleHour", 1).toInt();
        t.scheduleMinute = s.value("scheduleMinute", 0).toInt();
        t.overwrite = s.value("overwrite", true).toBool();
        t.bwLimit = s.value("bwLimit", false).toBool();
        t.bwLimitKB = s.value("bwLimitKB", 700).toInt();
        t.enabled = s.value("enabled", true).toBool();
        t.priority = s.value("priority", "Below Normal").toString();
        t.enableLog = s.value("enableLog", true).toBool();
        t.logFile = s.value("logFile").toString();
        t.sendEmail = s.value("sendEmail", false).toBool();
        t.preCommand = s.value("preCommand").toString();
        m_tasks.append(t);
    }
    s.endArray();
}

void SchedulerDialog::saveTasks() {
    QSettings s("RcloneCommander", "scheduler");
    s.beginWriteArray("tasks", m_tasks.size());
    for (int i = 0; i < m_tasks.size(); ++i) {
        s.setArrayIndex(i);
        const auto &t = m_tasks[i];
        s.setValue("id", t.id);
        s.setValue("name", t.name);
        s.setValue("operation", t.operation);
        s.setValue("srcPath", t.srcPath);
        s.setValue("dstPath", t.dstPath);
        s.setValue("scheduleType", t.scheduleType);
        s.setValue("scheduleHour", t.scheduleHour);
        s.setValue("scheduleMinute", t.scheduleMinute);
        s.setValue("overwrite", t.overwrite);
        s.setValue("bwLimit", t.bwLimit);
        s.setValue("bwLimitKB", t.bwLimitKB);
        s.setValue("enabled", t.enabled);
        s.setValue("priority", t.priority);
        s.setValue("enableLog", t.enableLog);
        s.setValue("logFile", t.logFile);
        s.setValue("sendEmail", t.sendEmail);
        s.setValue("preCommand", t.preCommand);
    }
    s.endArray();
}

void SchedulerDialog::populateTaskList() {
    m_taskList->clear();
    for (const auto &t : m_tasks) {
        auto *item = new QListWidgetItem(t.name.isEmpty() ? "(unnamed)" : t.name, m_taskList);
        item->setIcon(QIcon::fromTheme(t.enabled ? "media-playback-start" : "media-playback-pause",
                                       QIcon::fromTheme("system-run")));
    }
}

void SchedulerDialog::populateForm(const ScheduledTask &t) {
    m_nameEdit->setText(t.name);
    m_operationCombo->setCurrentText(t.operation.isEmpty() ? "Copy" : t.operation);
    m_srcEdit->setText(t.srcPath);
    m_dstEdit->setText(t.dstPath);
    m_schedTypeCombo->setCurrentText(t.scheduleType.isEmpty() ? "Daily" :
        (t.scheduleType[0].toUpper() + t.scheduleType.mid(1)));
    m_hourSpin->setValue(t.scheduleHour);
    m_minuteSpin->setValue(t.scheduleMinute);
    m_overwriteChk->setChecked(t.overwrite);
    m_encryptChk->setChecked(t.encrypt);
    m_bwChk->setChecked(t.bwLimit);
    m_bwSpin->setValue(t.bwLimitKB);
    m_enabledChk->setChecked(t.enabled);
    m_priorityCombo->setCurrentText(t.priority);
    m_preCommandEdit->setText(t.preCommand);
    m_enableLogChk->setChecked(t.enableLog);
    m_logFileEdit->setText(t.logFile);
    m_emailChk->setChecked(t.sendEmail);
}

ScheduledTask SchedulerDialog::formToTask() const {
    ScheduledTask t;
    if (m_selectedIndex >= 0 && m_selectedIndex < m_tasks.size())
        t.id = m_tasks[m_selectedIndex].id;
    if (t.id.isEmpty())
        t.id = QUuid::createUuid().toString(QUuid::WithoutBraces);

    t.name = m_nameEdit->text();
    t.operation = m_operationCombo->currentText().toLower();
    t.srcPath = m_srcEdit->text();
    t.dstPath = m_dstEdit->text();
    t.scheduleType = m_schedTypeCombo->currentText().toLower();
    t.scheduleHour = m_hourSpin->value();
    t.scheduleMinute = m_minuteSpin->value();
    t.overwrite = m_overwriteChk->isChecked();
    t.encrypt = m_encryptChk->isChecked();
    t.bwLimit = m_bwChk->isChecked();
    t.bwLimitKB = m_bwSpin->value();
    t.enabled = m_enabledChk->isChecked();
    t.priority = m_priorityCombo->currentText();
    t.preCommand = m_preCommandEdit->text();
    t.enableLog = m_enableLogChk->isChecked();
    t.logFile = m_logFileEdit->text();
    t.sendEmail = m_emailChk->isChecked();
    return t;
}

void SchedulerDialog::onNewTask() {
    ScheduledTask t;
    t.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    t.name = "New Task";
    t.operation = "copy";
    t.scheduleType = "daily";
    t.scheduleHour = 1;
    t.enabled = true;
    t.enableLog = true;
    t.logFile = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
                + "/Logs/ScheduledTasksLog-{DATE}.txt";
    m_tasks.append(t);
    populateTaskList();
    m_taskList->setCurrentRow(m_tasks.size() - 1);
}

void SchedulerDialog::onDeleteTask() {
    int row = m_taskList->currentRow();
    if (row < 0 || row >= m_tasks.size()) return;
    if (QMessageBox::question(this, "Delete Task",
        QString("Delete task '%1'?").arg(m_tasks[row].name)) != QMessageBox::Yes) return;
    m_tasks.removeAt(row);
    saveTasks();
    populateTaskList();
}

void SchedulerDialog::onRunNow() {
    int row = m_taskList->currentRow();
    if (row < 0 || row >= m_tasks.size()) return;
    QMessageBox::information(this, "Run Now",
        QString("Task '%1' would start now.\n(Actual scheduling requires a system daemon integration.)")
        .arg(m_tasks[row].name));
}

void SchedulerDialog::onTaskSelected(int row) {
    m_selectedIndex = row;
    if (row >= 0 && row < m_tasks.size())
        populateForm(m_tasks[row]);
}

void SchedulerDialog::onSave() {
    if (m_selectedIndex >= 0 && m_selectedIndex < m_tasks.size()) {
        m_tasks[m_selectedIndex] = formToTask();
        saveTasks();
        populateTaskList();
        m_taskList->setCurrentRow(m_selectedIndex);
        QMessageBox::information(this, "Saved", "Task saved successfully.");
    } else {
        accept();
    }
}
