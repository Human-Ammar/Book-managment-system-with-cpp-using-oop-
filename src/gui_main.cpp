// Bookshop Management System - GUI entry point (Qt Widgets).
// Usage: bookshop_gui [--data <folder>]
#include <QApplication>
#include <QDir>
#include <QFileInfo>
#include "MainWindow.h"

// Finds the data folder: --data, ./data, <exe dir>/data or <exe dir>/../data (first one containing books.txt).
static std::string findDataDir(int argc, char** argv) {
    for (int i = 1; i + 1 < argc; ++i)
        if (QString(argv[i]) == "--data") return argv[i + 1];
    const QString exeDir = QCoreApplication::applicationDirPath();
    for (const QString& d : {QDir::currentPath() + "/data", exeDir + "/data", exeDir + "/../data"})
        if (QFileInfo::exists(d + "/books.txt")) return QDir(d).absolutePath().toStdString();
    return (QDir::currentPath() + "/data").toStdString();
}

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    MainWindow w(findDataDir(argc, argv));
    if (!w.login()) return 0;
    w.resize(1100, 650);
    w.show();
    return app.exec();
}
