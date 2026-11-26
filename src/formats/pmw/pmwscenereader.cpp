#include <printworks/pmwscenereader.h>
#include <printworks/pmwarrayreader.h>
#include "pmwimage.h"

#include "../../core/binaryreader.h"

#include <QStringDecoder>
#include <QtMath>

#include <cmath>
#include <stdexcept>
#include <utility>

namespace {

using namespace printworks;

const PmwRecord &requireRecord(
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
                    "Unexpected record type");

            return record;
        }
    }

    throw std::runtime_error("Record not found");
}

QRectF readBounds(
    const BinaryReader &reader,
    qsizetype offset)
{
    const double left   = reader.i32(offset);
    const double top    = reader.i32(offset + 4);
    const double right  = reader.i32(offset + 8);
    const double bottom = reader.i32(offset + 12);

    return QRectF(
        left,
        top,
        right - left,
        bottom - top
    );
}


void decodeGraphic(
    const PmwDocument &document,
    PmwSceneObject &object)
{
    const auto &graphic = requireRecord(
        document,
        object.recordId,
        0x22
    );

    // Other graphic subtypes remain unsupported.

    if (graphic.payload.size() < 0x80)
        return;

    if (graphic.payload.mid(0x78, 4) != "DIPL")
        return;

    BinaryReader graphicReader(graphic.payload);

    object.imageMetadataId =
        graphicReader.u32(0x7c);

    const auto &metadata = requireRecord(
        document,
        object.imageMetadataId,
        0x05
    );

    BinaryReader metadataReader(metadata.payload);

    object.imageDataId =
        metadataReader.u32(0x06);

    const auto &imageData = requireRecord(
        document,
        object.imageDataId,
        0x0b
    );

    object.image = PmwImage::decode(imageData);
}

void decodeText(
    const PmwDocument &document,
    PmwSceneObject &object)
{
    const auto &layout = requireRecord(
        document,
        object.recordId,
        0x1f
    );

    BinaryReader layoutReader(layout.payload);

    object.textResourceId =
        layoutReader.u32(0x02);

    const auto &resource = requireRecord(
        document,
        object.textResourceId,
        0x1e
    );

    BinaryReader resourceReader(resource.payload);

    object.textArrayId =
        resourceReader.u32(0x04);

    object.formattingArrayId =
        resourceReader.u32(0x08);

    requireRecord(
        document,
        object.textArrayId,
        0x14
    );

    const auto array = PmwArrayReader::read(
        document,
        object.textArrayId
    );

    if (array.elementSize != 2)
        throw std::runtime_error(
            "Invalid text element size");

    QStringDecoder decoder(
        QStringDecoder::Utf16LE
    );

    object.text = decoder(array.data);

    if (decoder.hasError())
        throw std::runtime_error(
            "Invalid UTF-16 text");
}

}

namespace printworks {

double PmwSceneObject::rotationDegrees() const
{
    return std::remainder(
        -qRadiansToDegrees(rotationRadians),
        360.0
    );
}

PmwScene PmwSceneReader::read(
    const PmwDocument &document)
{
    PmwScene scene;

    // Decode page geometry.

    const auto &page = requireRecord(
        document,
        0x02,
        0x02
    );

    BinaryReader pageReader(page.payload);

    scene.pageSize = QSizeF(
        pageReader.i32(0x0a),
        pageReader.i32(0x0e)
    );

    if (scene.pageSize.isEmpty())
        throw std::runtime_error(
            "Invalid page dimensions");

    // Resolve the scene table.

    const auto sceneId =
        pageReader.u32(0x12);

    const auto &table = requireRecord(
        document,
        sceneId,
        0x04
    );

    BinaryReader reader(table.payload);

    qsizetype cursor = 0;
    bool terminated = false;

    while (cursor < reader.size())
    {
        const auto type = reader.u16(cursor);
        const auto length = reader.u32(cursor + 2);

        reader.bytes(cursor + 6, length);

        const qsizetype objectSize =
            6 + qsizetype(length);

        const auto raw = reader.bytes(
            cursor,
            objectSize
        );

        const auto objectOffset = cursor;

        cursor += objectSize;

        // End-of-table marker.

        if (type == 0)
        {
            if (length != 0)
                throw std::runtime_error(
                    "Invalid scene terminator");

            terminated = true;
            break;
        }

        // Known non-artwork entries.

        if (type == 0x0fa0 || type == 0x0fa1)
            continue;

        // Preserve knowledge of unsupported types.

        if (type != quint16(PmwObjectType::Text) &&
            type != quint16(PmwObjectType::Graphic))
        {
            scene.unhandledTypes.append(type);
            continue;
        }

        BinaryReader objectReader(raw);

        PmwSceneObject object;

        object.type =
            static_cast<PmwObjectType>(type);

        object.sceneOffset = objectOffset;

        object.rawData = QByteArray(
            raw.data(),
            raw.size()
        );

        object.rotationRadians =
            objectReader.f64(0x08);

        if (!std::isfinite(object.rotationRadians))
            throw std::runtime_error(
                "Invalid object rotation");

        object.transformedBounds =
            readBounds(objectReader, 0xa8);

        object.bounds =
            readBounds(objectReader, 0xb8);

        object.recordId =
            objectReader.u32(0xe0);

        switch (object.type)
        {
            case PmwObjectType::Text:
                decodeText(document, object);
                break;

            case PmwObjectType::Graphic:
                decodeGraphic(document, object);
                break;
        }

        scene.objects.append(std::move(object));
    }

    if (!terminated)
        throw std::runtime_error(
            "Missing scene terminator");

    const auto tail = reader.bytes(
        cursor,
        reader.size() - cursor
    );

    if (!tail.isEmpty())
    {
        scene.trailingData = QByteArray(
            tail.data(),
            tail.size()
        );
    }

    return scene;
}

}
