#pragma once
#include <QDateTime>
#include <QStringList>
// Session-local: no private filenames/driver details are automatically sent or uploaded.
inline QStringList &printEvents() {static QStringList log;return log;}
inline void logPrintEvent(const QString &text) {
    auto &log=printEvents();log.append(QDateTime::currentDateTime().toString(Qt::ISODate)+" — "+text);
    while(log.size()>100)log.removeFirst();
}
