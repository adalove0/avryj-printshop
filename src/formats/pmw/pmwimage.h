
#pragma once

#include <avryj-printshop/pmwreader.h>

#include "../../core/binaryreader.h"

#include <QImage>

namespace avryj_printshop {

class PmwImage
{
public:
    static QByteArray extract(const PmwRecord &record)
    {
        if (record.type != 0x0b)
            throw std::runtime_error(
                "Not a PMW image data record");

        const BinaryReader reader(record.payload);

        const auto headerSize = reader.u16(0x00);
        const auto imageSize = reader.u32(0x04);
        const auto pathSize = reader.u16(0x08);

        if (headerSize != 6)
            throw std::runtime_error(
                "Unsupported image header");

        const qsizetype imageOffset =
            0x0a + qsizetype(pathSize);

        const auto data =
            reader.bytes(imageOffset, imageSize);

        return QByteArray(data.data(), data.size());
    }

    static QImage decode(const PmwRecord &record)
    {
        const auto image =
            QImage::fromData(extract(record));

        if (image.isNull())
            throw std::runtime_error(
                "Cannot decode embedded PMW image");

        return image;
    }
};

}
