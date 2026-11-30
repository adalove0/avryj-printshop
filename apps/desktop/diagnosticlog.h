#pragma once
#include <QDateTime>
#include <QStringList>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>
// Session-local: no private filenames/driver details are automatically sent or uploaded.
inline QStringList &printEvents() {static QStringList log;return log;}
inline void logPrintEvent(const QString &text) {
    auto &log=printEvents();log.append(QDateTime::currentDateTime().toString(Qt::ISODate)+" — "+text);
    while(log.size()>100)log.removeFirst();
}

// Separate, bounded local trace. Only fixed operation labels are written here;
// session diagnostics above may include filenames and must remain in memory.
inline QString &printTracePath() {static QString path;return path;}
inline void initializePrintTrace() {
    const auto dir=QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    if(!dir.isEmpty())printTracePath()=QDir(dir).filePath("print-trace.log");
}
inline void tracePrintStep(const QString &step) {
    const auto &path=printTracePath();if(path.isEmpty())return;
    if(!QDir().mkpath(QFileInfo(path).absolutePath()))return;
    QFile file(path);
    constexpr qint64 limit=128*1024;
    const auto mode=file.size()>=limit?QIODevice::Truncate:QIODevice::Append;
    if(!file.open(QIODevice::WriteOnly|mode))return;
    file.write((QDateTime::currentDateTime().toString(Qt::ISODateWithMs)+" — "+step+"\n").toUtf8());
    file.flush(); // Each checkpoint is closed before entering the driver again.
}
inline QString printTraceReport() {
    QFile file(printTracePath());
    if(!file.open(QIODevice::ReadOnly))return "No persistent print trace is available.";
    return QString::fromUtf8(file.read(256*1024));
}
