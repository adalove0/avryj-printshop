#pragma once

#include <QByteArray>
#include <QString>

namespace avryj_printshop {

class CompoundFile
{
public:
    static QByteArray readStream(
        const QString &filePath,
        const QByteArray &streamName
    );
};

}