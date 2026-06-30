#include "AccountManager.h"
#include <QUuid>
#include <QIcon>
#include <QDebug>

AccountManager& AccountManager::instance() {
    static AccountManager inst;
    return inst;
}

AccountManager::AccountManager() {
    load();
}

CloudAccount AccountManager::account(const QString &id) const {
    for (const auto &a : m_accounts)
        if (a.id == id) return a;
    return {};
}

void AccountManager::addAccount(const CloudAccount &acc) {
    CloudAccount a = acc;
    if (a.id.isEmpty()) a.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    m_accounts.append(a);
    save();
    emit accountAdded(a);
}

void AccountManager::updateAccount(const CloudAccount &acc) {
    for (auto &a : m_accounts) {
        if (a.id == acc.id) {
            a = acc;
            save();
            emit accountUpdated(acc);
            return;
        }
    }
}

void AccountManager::removeAccount(const QString &id) {
    m_accounts.removeIf([&](const CloudAccount &a){ return a.id == id; });
    save();
    emit accountRemoved(id);
}

void AccountManager::load() {
    QSettings s("RcloneCommander", "accounts");
    int count = s.beginReadArray("accounts");
    m_accounts.clear();
    for (int i = 0; i < count; ++i) {
        s.setArrayIndex(i);
        CloudAccount a;
        a.id = s.value("id").toString();
        a.name = s.value("name").toString();
        a.type = s.value("type").toString();
        a.remoteName = s.value("remoteName").toString();
        int pc = s.beginReadArray("params");
        for (int j = 0; j < pc; ++j) {
            s.setArrayIndex(j);
            a.params[s.value("key").toString()] = s.value("value").toString();
        }
        s.endArray();
        m_accounts.append(a);
    }
    s.endArray();
}

void AccountManager::save() {
    QSettings s("RcloneCommander", "accounts");
    s.beginWriteArray("accounts", m_accounts.size());
    for (int i = 0; i < m_accounts.size(); ++i) {
        s.setArrayIndex(i);
        const auto &a = m_accounts[i];
        s.setValue("id", a.id);
        s.setValue("name", a.name);
        s.setValue("type", a.type);
        s.setValue("remoteName", a.remoteName);
        s.beginWriteArray("params", a.params.size());
        int j = 0;
        for (auto it = a.params.begin(); it != a.params.end(); ++it, ++j) {
            s.setArrayIndex(j);
            s.setValue("key", it.key());
            s.setValue("value", it.value());
        }
        s.endArray();
    }
    s.endArray();
}

QList<AccountManager::CloudType> AccountManager::knownTypes() {
    return {
        {"drive",      "Google Drive",   "folder",  "Personal"},
        {"onedrive",   "OneDrive",       "folder",  "Personal"},
        {"dropbox",    "Dropbox",        "folder",  "Personal"},
        {"box",        "Box",            "folder",  "Business"},
        {"s3",         "Amazon S3",      "folder",  "Business"},
        {"b2",         "Backblaze B2",   "folder",  "Business"},
        {"azureblob",  "Azure Blob",     "folder",  "Business"},
        {"swift",      "OpenStack Swift","folder",  "Business"},
        {"sftp",       "SFTP",           "network", "NAS"},
        {"ftp",        "FTP",            "network", "NAS"},
        {"webdav",     "WebDAV",         "network", "NAS"},
        {"smb",        "SMB / CIFS",     "network", "NAS"},
        {"mega",       "Mega",           "folder",  "Personal"},
        {"pcloud",     "pCloud",         "folder",  "Personal"},
        {"nextcloud",  "Nextcloud",      "folder",  "Business"},
        {"owncloud",   "OwnCloud",       "folder",  "Business"},
        {"wasabi",     "Wasabi",         "folder",  "Business"},
        {"jottacloud", "Jottacloud",     "folder",  "Personal"},
        {"mediafire",  "MediaFire",      "folder",  "Personal"},
        {"yandex",     "Yandex Disk",    "folder",  "Personal"},
        {"mailru",     "Mail.ru Cloud",  "folder",  "Personal"},
    };
}

QIcon CloudAccount::icon() const {
    return QIcon::fromTheme("folder-cloud", QIcon::fromTheme("folder"));
}

QString CloudAccount::typeDisplayName() const {
    for (const auto &t : AccountManager::knownTypes())
        if (t.id == type) return t.displayName;
    return type;
}
