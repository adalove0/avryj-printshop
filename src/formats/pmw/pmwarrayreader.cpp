#include <avryj-printshop/pmwarrayreader.h>

#include "../../core/binaryreader.h"

#include <QHash>
#include <QSet>

#include <stdexcept>

namespace {

constexpr quint64 MaxArrayBytes = 256 * 1024 * 1024;

constexpr qsizetype DescriptorHeaderSize = 20;
constexpr qsizetype BlockHeaderSize = 12;
constexpr qsizetype BlockDataOffset = 14;

}

namespace avryj_printshop {

bool PmwArrayReader::isDescriptor(quint16 type)
{
    switch (type)
    {
        case 0x12:
        case 0x14:
        case 0x16:
        case 0x18:
        case 0x1a:
        case 0x1c:
            return true;

        default:
            return false;
    }
}

PmwArray PmwArrayReader::read(
    const PmwDocument &document,
    quint32 descriptorId)
{
    // build an index of active records

    QHash<quint32, const PmwRecord *> records;

    for (const auto &index : document.indexes)
    {
        for (const auto &record : index.records)
        {
            if (record.id == 0 ||
                records.contains(record.id))
            {
                throw std::runtime_error(
                    "Invalid or duplicate record ID");
            }

            records.insert(record.id, &record);
        }
    }

    const auto *descriptor =
        records.value(descriptorId, nullptr);

    if (!descriptor)
        throw std::runtime_error(
            "Array descriptor not found");

    if (!isDescriptor(descriptor->type))
        throw std::runtime_error(
            "Unsupported array descriptor type");

    // decode the array descriptor

    BinaryReader header(descriptor->payload);

    if (header.u16(0x00) != DescriptorHeaderSize)
        throw std::runtime_error(
            "Invalid array descriptor header");

    PmwArray array;

    array.descriptorId = descriptorId;
    array.descriptorType = descriptor->type;

    array.elementSize = header.u32(0x02);
    array.elementCount = header.u32(0x06);
    array.unknown = header.u32(0x0a);
    array.firstBlockId = header.u32(0x0e);
    array.allocationParameter = header.u32(0x12);

    if (array.elementSize == 0)
        throw std::runtime_error(
            "Invalid array element size");

    const quint64 totalBytes =
        quint64(array.elementSize) *
        array.elementCount;

    if (totalBytes > MaxArrayBytes)
        throw std::runtime_error(
            "Array exceeds allocation limit");

    array.data.reserve(qsizetype(totalBytes));

    // traverse the linked blocks

    QSet<quint32> visited;

    quint32 blockId = array.firstBlockId;

    const quint16 expectedType =
        descriptor->type + 1;

    while (blockId != 0)
    {
        if (visited.contains(blockId))
            throw std::runtime_error(
                "Circular array block reference");

        visited.insert(blockId);

        const auto *block =
            records.value(blockId, nullptr);

        if (!block)
            throw std::runtime_error(
                "Array block not found");

        if (block->type != expectedType)
            throw std::runtime_error(
                "Unexpected array block type");

        BinaryReader reader(block->payload);

        if (reader.u16(0x00) != BlockHeaderSize)
            throw std::runtime_error(
                "Invalid array block header");

        const auto elementSize = reader.u32(0x02);
        const auto elementCount = reader.u32(0x06);
        const auto nextBlockId = reader.u32(0x0a);

        if (elementSize != array.elementSize)
            throw std::runtime_error(
                "Inconsistent array element size");

        const quint64 blockBytes =
            quint64(elementSize) * elementCount;

        const quint64 remaining =
            totalBytes - quint64(array.data.size());

        if (blockBytes > remaining)
            throw std::runtime_error(
                "Array block exceeds declared size");

        const auto data = reader.bytes(
            BlockDataOffset,
            qsizetype(blockBytes)
        );

        array.data.append(
            data.data(),
            data.size()
        );

        array.blockIds.append(blockId);

        blockId = nextBlockId;
    }

    // verify the reconstructed array

    if (quint64(array.data.size()) != totalBytes)
        throw std::runtime_error(
            "Array size does not match descriptor");

    return array;
}

}
