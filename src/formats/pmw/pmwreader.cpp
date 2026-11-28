#include <avryj-printshop/pmwreader.h>
#include <avryj-printshop/compoundfile.h>

#include "../../core/binaryreader.h"

#include <stdexcept>
#include <utility>

namespace {

constexpr auto Signature = "PrintMaster Gold Document";

constexpr qsizetype SizeOffset = 0x29;
constexpr qsizetype IndexDirectoryPointerOffset = 0x37;
constexpr qsizetype IndexDirectoryPrefixSize = 4;
constexpr qsizetype MaxIndexes = 16;
constexpr qsizetype IndexDirectorySize =
    IndexDirectoryPrefixSize + MaxIndexes * sizeof(quint32);
constexpr qsizetype IndexEntries = 64;
constexpr qsizetype IndexEntrySize = 6;
constexpr qsizetype RecordHeaderSize = 8;

}

namespace avryj_printshop {

PmwDocument PmwReader::read(const QString &filePath)
{
    return parse(
        CompoundFile::readStream(
            filePath,
            "PMW Document"
        )
    );
}

PmwDocument PmwReader::parse(const QByteArray &stream)
{
    BinaryReader reader(stream);

    if (!stream.startsWith(Signature))
        throw std::runtime_error(
            "Invalid PMW signature");

    PmwDocument document;

    document.rawData = stream;
    document.declaredSize = reader.u32(SizeOffset);

    const qsizetype directoryOffset =
        reader.u32(IndexDirectoryPointerOffset);

    if (directoryOffset < RecordHeaderSize)
        throw std::runtime_error(
            "Invalid PMW index directory offset");

    reader.bytes(directoryOffset, IndexDirectorySize);

    const qsizetype directoryHeader =
        directoryOffset - RecordHeaderSize;

    if (reader.u8(directoryHeader) != 4 ||
        reader.u24(directoryHeader + 1) != IndexDirectorySize)
    {
        throw std::runtime_error(
            "Invalid PMW index directory header");
    }

    for (qsizetype slot = 0; slot < MaxIndexes; ++slot)
    {
        const auto pointer =
            directoryOffset + IndexDirectoryPrefixSize +
            slot * sizeof(quint32);

        PmwIndex index;
        index.offset = reader.u32(pointer);

        if (index.offset == 0)
            continue;

        if (index.offset < RecordHeaderSize)
            throw std::runtime_error(
                "Invalid PMW index offset");

        const qsizetype header =
            index.offset - RecordHeaderSize;

        const auto marker = reader.u8(header);
        const auto size = reader.u24(header + 1);
        const auto id = reader.u32(header + 4);

        if (marker != 3 ||
            size != IndexEntries * IndexEntrySize ||
            id != slot)
        {
            throw std::runtime_error(
                "Invalid PMW index header");
        }

        reader.bytes(
            index.offset,
            IndexEntries * IndexEntrySize
        );

        for (qsizetype i = 0; i < IndexEntries; ++i)
        {
            const qsizetype entry =
                index.offset + i * IndexEntrySize;

            PmwRecord record;

            record.type = reader.u16(entry);
            record.offset = reader.u32(entry + 2);

            if (record.type == 0)
                continue;

            if (record.offset < RecordHeaderSize)
                throw std::runtime_error(
                    "Invalid PMW record offset");

            const qsizetype header =
                record.offset - RecordHeaderSize;

            record.marker = reader.u8(header);
            record.size = reader.u24(header + 1);
            record.id = reader.u32(header + 4);

            if (record.marker != 2 || record.id != slot * IndexEntries + i + 1)
                throw std::runtime_error("Invalid indexed PMW record header");

            const auto payload = reader.bytes(
                record.offset,
                record.size
            );

            record.payload = QByteArray(
                payload.data(),
                payload.size()
            );

            index.records.append(std::move(record));
        }

        document.indexes.append(std::move(index));
    }

    return document;
}

}