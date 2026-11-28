#pragma once

#include <avryj-printshop/pmwreader.h>

namespace avryj_printshop {

struct PmwArray
{
    quint32 descriptorId = 0;
    quint16 descriptorType = 0;

    quint32 elementSize = 0;
    quint32 elementCount = 0;

    quint32 unknown = 0;
    quint32 firstBlockId = 0;
    quint32 allocationParameter = 0;

    QList<quint32> blockIds;

    QByteArray data;
};

class PmwArrayReader
{
public:
    static bool isDescriptor(quint16 type);

    static PmwArray read(
        const PmwDocument &document,
        quint32 descriptorId
    );
};

}
