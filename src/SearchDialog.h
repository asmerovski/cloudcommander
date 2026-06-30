#pragma once
#include <QDialog>
#include <QLineEdit>
#include <QComboBox>
#include <QCheckBox>
#include <QTreeWidget>
#include <QLabel>
#include <QPushButton>
#include <QProcess>
#include "RcloneBackend.h"

class SearchDialog : public QDialog {
    Q_OBJECT
public:
    explicit SearchDialog(RcloneBackend *backend,
                          const QString &startPath = QString(),
                          QWidget *parent = nullptr);

signals:
    void navigateRequested(const QString &path);

private slots:
    void onSearch();
    void onStop();
    void onResultActivated(QTreeWidgetItem *item, int col);
    void onReadOutput();
    void onProcessFinished(int code);

private:
    void setupUI();
    void appendResult(const QString &path, bool isDir, qint64 size);

    RcloneBackend  *m_backend;
    QProcess       *m_process = nullptr;

    QLineEdit      *m_patternEdit;
    QComboBox      *m_locationCombo;
    QLineEdit      *m_locationEdit;
    QCheckBox      *m_caseChk;
    QCheckBox      *m_regexChk;
    QCheckBox      *m_dirsChk;

    QTreeWidget    *m_results;
    QLabel         *m_statusLabel;
    QPushButton    *m_searchBtn;
    QPushButton    *m_stopBtn;

    int             m_resultCount = 0;
    QString         m_searchRoot;
};
