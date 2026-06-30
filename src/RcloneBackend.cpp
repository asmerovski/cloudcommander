#include "RcloneBackend.h"
#include <QProcess>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonValue>
#include <QStandardPaths>
#include <QFileInfo>
#include <QDebug>

RcloneBackend::RcloneBackend(QObject *parent) : QObject(parent) {
    // Try common paths
    QStringList candidates = {
        "rclone",
        "/usr/bin/rclone",
        "/usr/local/bin/rclone",
        QStandardPaths::findExecutable("rclone")
    };
    for (const auto &c : candidates) {
        if (!c.isEmpty() && QFileInfo::exists(c)) {
            m_rclonePath = c;
            break;
        }
    }
    if (m_rclonePath.isEmpty())
        m_rclonePath = "rclone"; // fallback, will fail gracefully
}

bool RcloneBackend::isAvailable() {
    QProcess p;
    p.start("rclone", {"version"});
    p.waitForFinished(3000);
    return p.exitCode() == 0;
}

QString RcloneBackend::version() {
    QProcess p;
    p.start("rclone", {"version"});
    p.waitForFinished(3000);
    QString out = p.readAllStandardOutput();
    auto lines = out.split('\n');
    return lines.isEmpty() ? QString() : lines.first().trimmed();
}

QProcess* RcloneBackend::makeProcess(QObject *ctx) {
    auto *proc = new QProcess(ctx ? ctx : this);
    proc->setProgram(m_rclonePath);
    return proc;
}

QStringList RcloneBackend::baseArgs() const {
    return {"--use-json-log", "--stats=1s"};
}

QProcess* RcloneBackend::listDir(const QString &path, QObject *ctx) {
    auto *proc = makeProcess(ctx);
    QStringList args = {"lsjson", "--no-modtime=false", "--stat=false", path};
    proc->setArguments(args);
    proc->start();
    return proc;
}

QProcess* RcloneBackend::listRemotes(QObject *ctx) {
    auto *proc = makeProcess(ctx);
    proc->setArguments({"listremotes", "--long"});
    proc->start();
    return proc;
}

QProcess* RcloneBackend::copyFile(const QString &src, const QString &dst, QObject *ctx) {
    auto *proc = makeProcess(ctx);
    proc->setArguments({"copyto", "--use-json-log", "--stats=500ms", "--progress", src, dst});
    proc->start();
    return proc;
}

QProcess* RcloneBackend::moveFile(const QString &src, const QString &dst, QObject *ctx) {
    auto *proc = makeProcess(ctx);
    proc->setArguments({"moveto", "--use-json-log", "--stats=500ms", src, dst});
    proc->start();
    return proc;
}

QProcess* RcloneBackend::deleteFile(const QString &path, QObject *ctx) {
    auto *proc = makeProcess(ctx);
    // Use deletefile for single file, delete for directory
    proc->setArguments({"deletefile", path});
    proc->start();
    return proc;
}

QProcess* RcloneBackend::mkdir(const QString &path, QObject *ctx) {
    auto *proc = makeProcess(ctx);
    proc->setArguments({"mkdir", path});
    proc->start();
    return proc;
}

QProcess* RcloneBackend::rename(const QString &src, const QString &dst, QObject *ctx) {
    auto *proc = makeProcess(ctx);
    proc->setArguments({"moveto", src, dst});
    proc->start();
    return proc;
}

QProcess* RcloneBackend::sync(const QString &src, const QString &dst,
                               bool dryRun, bool deleteExtraneous,
                               bool compress, int bwLimit,
                               bool checksum, QObject *ctx) {
    auto *proc = makeProcess(ctx);
    QStringList args = {"sync", "--use-json-log", "--stats=500ms"};
    if (dryRun) args << "--dry-run";
    if (!deleteExtraneous) args << "--no-delete-dst-during-sync=false"; // default sync deletes
    if (compress) args << "--compress-level=6";
    if (bwLimit > 0) args << QString("--bwlimit=%1k").arg(bwLimit);
    if (checksum) args << "--checksum";
    args << src << dst;
    proc->setArguments(args);
    proc->start();
    return proc;
}

QProcess* RcloneBackend::copyDir(const QString &src, const QString &dst,
                                  bool dryRun, int bwLimit, QObject *ctx) {
    auto *proc = makeProcess(ctx);
    QStringList args = {"copy", "--use-json-log", "--stats=500ms"};
    if (dryRun) args << "--dry-run";
    if (bwLimit > 0) args << QString("--bwlimit=%1k").arg(bwLimit);
    args << src << dst;
    proc->setArguments(args);
    proc->start();
    return proc;
}

QProcess* RcloneBackend::createRemote(const QString &name, const QString &type,
                                       const QMap<QString,QString> &params, QObject *ctx) {
    auto *proc = makeProcess(ctx);
    QStringList args = {"config", "create", name, type};
    for (auto it = params.begin(); it != params.end(); ++it) {
        args << it.key() << it.value();
    }
    proc->setArguments(args);
    proc->start();
    return proc;
}

QProcess* RcloneBackend::deleteRemote(const QString &name, QObject *ctx) {
    auto *proc = makeProcess(ctx);
    proc->setArguments({"config", "delete", name});
    proc->start();
    return proc;
}

QList<RcloneFile> RcloneBackend::parseListJson(const QByteArray &json) {
    QList<RcloneFile> result;
    QJsonParseError err;
    auto doc = QJsonDocument::fromJson(json, &err);
    if (err.error != QJsonParseError::NoError || !doc.isArray())
        return result;

    for (const auto &val : doc.array()) {
        auto obj = val.toObject();
        RcloneFile f;
        f.name = obj["Name"].toString();
        f.path = obj["Path"].toString();
        f.size = obj["Size"].toVariant().toLongLong();
        f.isDir = obj["IsDir"].toBool();
        f.mimeType = obj["MimeType"].toString();
        QString mt = obj["ModTime"].toString();
        if (!mt.isEmpty())
            f.modTime = QDateTime::fromString(mt, Qt::ISODateWithMs);
        result.append(f);
    }
    return result;
}

QList<RcloneRemote> RcloneBackend::parseRemotesJson(const QByteArray &data) {
    QList<RcloneRemote> result;
    // listremotes --long gives lines like: "remote: type"
    for (const auto &line : QString(data).split('\n')) {
        auto trimmed = line.trimmed();
        if (trimmed.isEmpty()) continue;
        auto parts = trimmed.split(':');
        if (parts.size() >= 2) {
            RcloneRemote r;
            r.name = parts[0].trimmed();
            r.type = parts.mid(1).join(':').trimmed();
            result.append(r);
        }
    }
    return result;
}

bool RcloneBackend::parseStats(const QByteArray &line, TransferStats &stats) {
    // rclone JSON log stats line format
    QJsonParseError err;
    auto doc = QJsonDocument::fromJson(line, &err);
    if (err.error != QJsonParseError::NoError) return false;
    auto obj = doc.object();
    if (obj["level"].toString() != "info") return false;
    auto statsObj = obj["stats"].toObject();
    if (statsObj.isEmpty()) return false;

    stats.bytes = statsObj["bytes"].toVariant().toLongLong();
    stats.totalBytes = statsObj["totalBytes"].toVariant().toLongLong();
    stats.files = statsObj["transfers"].toInt();
    stats.totalFiles = statsObj["totalTransfers"].toInt();
    stats.speed = statsObj["speed"].toDouble();

    if (stats.totalBytes > 0)
        stats.percentage = int(100.0 * stats.bytes / stats.totalBytes);

    double eta = statsObj["eta"].toDouble(-1);
    if (eta >= 0) {
        int sec = int(eta);
        stats.eta = QString("%1:%2:%3")
            .arg(sec/3600, 2, 10, QChar('0'))
            .arg((sec%3600)/60, 2, 10, QChar('0'))
            .arg(sec%60, 2, 10, QChar('0'));
    }
    return true;
}
