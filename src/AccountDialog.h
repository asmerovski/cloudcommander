#pragma once
#include <QDialog>
#include <QListWidget>
#include <QStackedWidget>
#include <QLineEdit>
#include <QComboBox>
#include <QFormLayout>
#include <QLabel>
#include <QPushButton>
#include <QTabBar>
#include "AccountManager.h"

class AccountDialog : public QDialog {
    Q_OBJECT
public:
    explicit AccountDialog(QWidget *parent = nullptr);

    // Returns the newly created/edited account (if accepted)
    CloudAccount result() const { return m_result; }

private slots:
    void onTypeSelected(QListWidgetItem *item);
    void onCategoryChanged(int idx);
    void onAccept();

private:
    void setupUI();
    void buildTypeGrid(const QString &category);

    QTabBar *m_categoryTabs;
    QListWidget *m_typeList; // grid of cloud types
    QWidget *m_typeGrid;

    QLineEdit *m_nameEdit;
    QLineEdit *m_remoteNameEdit;

    // Dynamic param fields (SFTP/FTP host, user, pass etc)
    QWidget *m_paramWidget;
    QFormLayout *m_paramForm;

    QLabel *m_descLabel;

    QString m_selectedType;
    CloudAccount m_result;
    QList<AccountManager::CloudType> m_filteredTypes;

    // Param line edits keyed by param name
    QMap<QString, QLineEdit*> m_paramEdits;
};
