#pragma once
#include <QObject>
#include <QList>
#include <QString>
#include <QProcess>
#include "RcloneBackend.h"
#include "TransferManager.h"

// Orchestrates file operations between panels using rclone
class FileOperations : public QObject {
    Q_OBJECT
public:
    explicit FileOperations(RcloneBackend *backend, TransferWidget *transferWidget, QObject *parent = nullptr);

    void copy(const QList<RcloneFile> &files, const QString &srcBase, const QString &dstPath);
    void move(const QList<RcloneFile> &files, const QString &srcBase, const QString &dstPath);

signals:
    void operationStarted(const QString &desc);
    void operationFinished(bool success, const QString &desc);
    void refreshSource();
    void refreshDest();

private:
    void runTransfer(const QString &src, const QString &dst, bool isMove, const QString &desc);

    RcloneBackend *m_backend;
    TransferWidget *m_transferWidget;
};
