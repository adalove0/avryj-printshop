#pragma once

#include <QByteArray>
#include <QString>

namespace printworks {

class CompoundFile
{
public:
    static QByteArray readStream(
        const QString &filePath,
        const QByteArray &streamName
    );
};

}