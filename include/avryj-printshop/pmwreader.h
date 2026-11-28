#pragma once

#include <QByteArray>
#include <QString>
#include <QList>

namespace avryj_printshop {

struct PmwRecord
{
    quint16 type = 0;
    quint32 id = 0;
    quint8 marker = 0;

    quint32 offset = 0;
    quint32 size = 0;

    QByteArray payload;
};

struct PmwIndex
{
    quint32 offset = 0;
    QList<PmwRecord> records;
};

struct PmwDocument
{
    quint32 declaredSize = 0;
    QByteArray rawData;

    QList<PmwIndex> indexes;
};

class PmwReader
{
public:
    static PmwDocument read(const QString &filePath);

    static PmwDocument parse(
        const QByteArray &stream);
};

}
