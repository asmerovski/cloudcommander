#pragma once
#include <QWidget>
#include <QString>
#include <QStringList>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QPushButton>
#include <QToolButton>

class BreadcrumbBar : public QWidget {
    Q_OBJECT
public:
    explicit BreadcrumbBar(QWidget *parent = nullptr);

    void setPath(const QString &path);
    QString path() const { return m_path; }

signals:
    void pathChanged(const QString &path);
    void refreshRequested();

private slots:
    void onSegmentClicked();
    void onAddressEditFinished();
    void toggleEdit();

private:
    void rebuild();
    QStringList segments() const;

    QString m_path;
    QHBoxLayout *m_layout;
    QWidget *m_crumbWidget;
    QLineEdit *m_addressEdit;
    QPushButton *m_refreshBtn;
    QToolButton *m_editBtn;
    bool m_editMode = false;
};
