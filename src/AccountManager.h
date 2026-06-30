#pragma once
#include <QObject>
#include <QList>
#include <QString>
#include <QSettings>
#include <QMap>
#include <QIcon>

struct CloudAccount {
    QString id;        // unique UUID
    QString name;      // display name
    QString type;      // rclone remote type: "drive", "s3", "sftp", etc
    QString remoteName;// rclone remote name (in rclone config)
    QMap<QString,QString> params; // extra params

    // UI helpers
    QIcon icon() const;
    QString typeDisplayName() const;
};

class AccountManager : public QObject {
    Q_OBJECT
public:
    static AccountManager& instance();

    QList<CloudAccount> accounts() const { return m_accounts; }
    CloudAccount account(const QString &id) const;

    void addAccount(const CloudAccount &acc);
    void updateAccount(const CloudAccount &acc);
    void removeAccount(const QString &id);

    void load();
    void save();

    // Well-known cloud types with display info
    struct CloudType {
        QString id;          // rclone type string
        QString displayName;
        QString iconName;    // theme icon or resource
        QString category;    // Personal / Business / NAS
    };
    static QList<CloudType> knownTypes();

signals:
    void accountAdded(const CloudAccount &acc);
    void accountRemoved(const QString &id);
    void accountUpdated(const CloudAccount &acc);

private:
    AccountManager();
    QList<CloudAccount> m_accounts;
};
