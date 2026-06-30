#include <QApplication>
#include <QDir>
#include <QStandardPaths>
#include "MainWindow.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName("RcloneCommander");
    app.setOrganizationName("RcloneCommander");
    app.setApplicationVersion("1.0.0");
    app.setWindowIcon(QIcon(":/icons/packaging/icons/scalable/rclone-commander.svg"));

    // Ensure log directory exists
    QDir().mkpath(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/Logs");

    // Register RcloneFile as a Qt meta type for use in QVariant
    qRegisterMetaType<RcloneFile>("RcloneFile");

    MainWindow w;
    w.show();
    return app.exec();
}
