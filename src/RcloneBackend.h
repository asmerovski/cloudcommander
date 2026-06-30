#pragma once
#include <QObject>
#include <QProcess>
#include <QJsonObject>
#include <QJsonArray>
#include <QString>
#include <QStringList>
#include <QDateTime>
#include <functional>

struct RcloneFile {
    QString name;
    QString path;
    qint64 size = 0;
    QDateTime modTime;
    bool isDir = false;
    QString mimeType;
};

struct RcloneRemote {
    QString name;
    QString type;
};

struct TransferStats {
    qint64 bytes = 0;
    qint64 totalBytes = 0;
    int files = 0;
    int totalFiles = 0;
    double speed = 0.0; // bytes/sec
    QString eta;
    int percentage = 0;
};

class RcloneBackend : public QObject {
    Q_OBJECT
public:
    explicit RcloneBackend(QObject *parent = nullptr);

    // Check rclone availability
    static bool isAvailable();
    static QString version();

    // List files at a path (remote:path or /local/path)
    QProcess* listDir(const QString &path, QObject *ctx = nullptr);

    // List configured remotes
    QProcess* listRemotes(QObject *ctx = nullptr);

    // File operations
    QProcess* copyFile(const QString &src, const QString &dst, QObject *ctx = nullptr);
    QProcess* moveFile(const QString &src, const QString &dst, QObject *ctx = nullptr);
    QProcess* deleteFile(const QString &path, QObject *ctx = nullptr);
    QProcess* mkdir(const QString &path, QObject *ctx = nullptr);
    QProcess* rename(const QString &src, const QString &dst, QObject *ctx = nullptr);

    // Sync
    QProcess* sync(const QString &src, const QString &dst,
                   bool dryRun = false,
                   bool deleteExtraneous = false,
                   bool compress = false,
                   int bwLimit = 0,
                   bool checksum = false,
                   QObject *ctx = nullptr);

    // Copy directory
    QProcess* copyDir(const QString &src, const QString &dst,
                      bool dryRun = false,
                      int bwLimit = 0,
                      QObject *ctx = nullptr);

    // Config management
    QProcess* createRemote(const QString &name, const QString &type,
                           const QMap<QString,QString> &params, QObject *ctx = nullptr);
    QProcess* deleteRemote(const QString &name, QObject *ctx = nullptr);

    // Parse ls JSON output into RcloneFile list
    static QList<RcloneFile> parseListJson(const QByteArray &json);

    // Parse remotes JSON output
    static QList<RcloneRemote> parseRemotesJson(const QByteArray &json);

    // Parse stats from rclone --use-json-log output line
    static bool parseStats(const QByteArray &line, TransferStats &stats);

    QString rclonePath() const { return m_rclonePath; }
    void setRclonePath(const QString &path) { m_rclonePath = path; }

signals:
    void error(const QString &msg);

private:
    QProcess* makeProcess(QObject *ctx);
    QStringList baseArgs() const;

    QString m_rclonePath;
};
