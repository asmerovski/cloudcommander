#include "FileOperations.h"
#include <QDebug>

FileOperations::FileOperations(RcloneBackend *backend, TransferWidget *transferWidget, QObject *parent)
    : QObject(parent), m_backend(backend), m_transferWidget(transferWidget)
{}

void FileOperations::copy(const QList<RcloneFile> &files, const QString &srcBase, const QString &dstPath) {
    for (const auto &f : files) {
        QString sep = srcBase.endsWith(':') ? "" : "/";
        QString src = srcBase + sep + f.name;
        QString dstSep = dstPath.endsWith(':') ? "" : "/";
        QString dst = dstPath + dstSep + f.name;

        QString desc = QString("Copy: %1").arg(f.name);
        runTransfer(src, dst, false, desc);
    }
}

void FileOperations::move(const QList<RcloneFile> &files, const QString &srcBase, const QString &dstPath) {
    for (const auto &f : files) {
        QString sep = srcBase.endsWith(':') ? "" : "/";
        QString src = srcBase + sep + f.name;
        QString dstSep = dstPath.endsWith(':') ? "" : "/";
        QString dst = dstPath + dstSep + f.name;

        QString desc = QString("Move: %1").arg(f.name);
        runTransfer(src, dst, true, desc);
    }
}

void FileOperations::runTransfer(const QString &src, const QString &dst, bool isMove, const QString &desc) {
    QProcess *proc;
    if (isMove)
        proc = m_backend->moveFile(src, dst, this);
    else
        proc = m_backend->copyFile(src, dst, this);

    int jobId = m_transferWidget->addTransfer(desc, src, dst, proc);
    emit operationStarted(desc);

    connect(proc, &QProcess::readyReadStandardError, this, [this, proc, jobId]() {
        while (proc->canReadLine()) {
            QByteArray line = proc->readLine().trimmed();
            TransferStats stats;
            if (RcloneBackend::parseStats(line, stats)) {
                m_transferWidget->updateProgress(jobId, stats.percentage, stats.speed, stats.eta);
            }
        }
    });

    connect(proc, QOverload<int,QProcess::ExitStatus>::of(&QProcess::finished),
            this, [this, proc, jobId, desc, isMove](int code, QProcess::ExitStatus) {
        bool ok = (code == 0);
        m_transferWidget->setStatus(jobId, ok ? "completed" : "failed");
        emit operationFinished(ok, desc);
        if (ok) {
            emit refreshDest();
            if (isMove) emit refreshSource();
        }
        proc->deleteLater();
    });
}
