#pragma once
#include <avryj-printshop/pmwscenereader.h>
#include "../../core/binaryreader.h"
#include <stdexcept>

namespace avryj_printshop::pmw_detail {

inline const PmwRecord &requireRecord(
    const PmwDocument &document,
    quint32 id,
    quint16 expectedType)
{
    for (const auto &index : document.indexes)
    {
        for (const auto &record : index.records)
        {
            if (record.id != id)
                continue;

            if (record.type != expectedType)
                throw std::runtime_error(
                    QString("Unexpected record type for record 0x%1 (expected 0x%2, got 0x%3)")
                        .arg(id,0,16).arg(expectedType,0,16).arg(record.type,0,16).toStdString());

            return record;
        }
    }

    throw std::runtime_error(QString("Record 0x%1 not found").arg(id,0,16).toStdString());
}

void decodeText(const PmwDocument &, PmwSceneObject &);
void decodeGraphic(const PmwDocument &, PmwSceneObject &);

} // namespace avryj_printshop::pmw_detail
