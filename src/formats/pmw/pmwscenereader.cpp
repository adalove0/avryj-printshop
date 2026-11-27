#include <printworks/pmwscenereader.h>
#include <printworks/pmwarrayreader.h>
#include "pmwimage.h"
#include "pmwpath.h"
#include "../../core/binaryreader.h"

#include <QStringDecoder>
#include <QtMath>
#include <QSet>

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

    if (graphic.payload.mid(0x7c, 5) ==
        QByteArray("Path\0", 5))
    {
        const auto decoded = PmwPath::decode(
            graphic.payload,
            object.bounds
        );

        object.vectorPath = decoded.path;
        object.vectorFill = decoded.fill;
        object.vectorStroke = decoded.stroke;

        object.vectorFillKind =
            decoded.fillKind;

        object.vectorStrokeKind =
            decoded.strokeKind;

        object.vectorStrokeWidthRaw =
            decoded.strokeWidthRaw;

        object.vectorAppearanceSupported =
            decoded.appearanceSupported;

        return;
    }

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

QList<PmwFormatEntry> readFormattingChain(
    const QByteArray &data,
    quint32 root)
{
    constexpr qsizetype EntrySize = 20;

    if (data.size() % EntrySize != 0)
        throw std::runtime_error(
            "Invalid formatting array size");

    const BinaryReader reader(data);

    const auto entryCount =
        data.size() / EntrySize;

    QList<PmwFormatEntry> entries;
    QSet<quint32> visited;

    quint32 index = root;

    while (index != 0)
    {
        if (index > entryCount)
            throw std::runtime_error(
                "Invalid formatting entry index");

        if (visited.contains(index))
            throw std::runtime_error(
                "Circular formatting chain");

        visited.insert(index);

        const qsizetype offset =
            (qsizetype(index) - 1) * EntrySize;

        PmwFormatEntry entry;

        entry.index = index;

        entry.spanLength =
            reader.u32(offset);

        entry.nextIndex =
            reader.u32(offset + 0x04);

        entry.attribute =
            reader.u16(offset + 0x08);

        entry.unknown =
            reader.u16(offset + 0x0a);

        entry.value =
            reader.u32(offset + 0x0c);

        entry.auxiliaryValue =
            reader.u32(offset + 0x10);

        entries.append(entry);

        index = entry.nextIndex;
    }

    return entries;
}

QString readFontFamily(
    const PmwDocument &document,
    quint32 fontId)
{
    const auto &record =
        requireRecord(document, fontId, 0x03);

    const BinaryReader reader(record.payload);

    const auto length = reader.u16(0x0c);

    const auto bytes =
        reader.bytes(0x0e, length);

    QString family = QString::fromLatin1(
        bytes.data(),
        bytes.size()
    );

    const auto terminator =
        family.indexOf(QChar(u'\0'));

    if (terminator >= 0)
        family.truncate(terminator);

    return family;
}

void applyTextAttribute(
    const PmwDocument &document,
    PmwTextStyle &style,
    const PmwFormatEntry &entry)
{
    switch (
        static_cast<PmwAttribute>(
            entry.attribute))
    {
    case PmwAttribute::FontFamily:
        style.fontFamily =
            readFontFamily(
                document,
                entry.value
            );
        break;

    case PmwAttribute::FontSize:
        style.pointSize =
            entry.value / 65536.0;
        break;

    case PmwAttribute::Bold:
        style.bold = entry.value != 0;
        break;

    case PmwAttribute::Italic:
        style.italic = entry.value != 0;
        break;

    case PmwAttribute::Underline:
        style.underline = entry.value != 0;
        break;

    case PmwAttribute::TextColor:
        style.color = QColor(
            255 - ((entry.value >> 16) & 0xff),
            255 - ((entry.value >> 8) & 0xff),
            255 - (entry.value & 0xff)
        );
        break;

    default:
        // Paragraph geometry is handled by
        // the cached layout. Unknown attributes
        // remain available in the raw entries.
        break;
    }
}

void resolveParagraphFormatting(
    const PmwDocument &document,
    PmwSceneObject &object,
    const PmwTextParagraph &paragraph)
{
    PmwTextStyle state;

    state.fontFamily = readFontFamily(
        document,
        paragraph.defaultFontId
    );

    const auto &styleRecord =
        requireRecord(
            document,
            paragraph.styleId,
            0x20
        );

    const BinaryReader styleReader(
        styleRecord.payload
    );

    const auto nameLength =
        styleReader.u16(0x14);

    const auto name =
        styleReader.bytes(
            0x16,
            nameLength
        );

    // Currently verified for the Pos style.
    if (name.size() == 4 &&
        QByteArray(name.data(), name.size())
            == QByteArray("Pos\0", 4))
    {
        state.pointSize =
            styleReader.u32(0x64) / 65536.0;
    }

    for (const auto &entry :
         paragraph.initialFormatting)
    {
        applyTextAttribute(
            document,
            state,
            entry
        );
    }

    qsizetype cursor = paragraph.textOffset;

    auto appendSpan = [&](quint32 count)
    {
        if (count == 0)
            return;

        PmwTextSpan span;

        span.textOffset = cursor;
        span.characterCount = count;
        span.style = state;

        object.textSpans.append(span);

        cursor += count;
    };

    appendSpan(paragraph.initialSpanLength);

    for (const auto &entry :
         paragraph.localFormatting)
    {
        applyTextAttribute(
            document,
            state,
            entry
        );

        appendSpan(entry.spanLength);
    }

    if (cursor != paragraph.textOffset +
                  paragraph.characterCount)
    {
        throw std::runtime_error(
            "Resolved text span length mismatch");
    }
}

void decodeTextLayout(
    const PmwDocument &document,
    PmwSceneObject &object,
    const BinaryReader &layout,
    const BinaryReader &resource)
{
    const auto readArray =
        [&](quint32 id,
            quint16 type,
            quint32 elementSize)
    {
        requireRecord(document, id, type);

        auto array =
            PmwArrayReader::read(document, id);

        if (array.elementSize != elementSize)
            throw std::runtime_error(
                "Unexpected layout element size");

        return array;
    };

    const auto paragraphs = readArray(
        resource.u32(0x0c), 0x1a, 36
    );

    const auto lines = readArray(
        layout.u32(0x12), 0x1c, 44
    );

    const auto fragments = readArray(
        layout.u32(0x16), 0x16, 32
    );

    const auto formatting = readArray(
        resource.u32(0x08), 0x18, 20
    );

    object.formattingData = formatting.data;

    // Decode logical paragraphs.

    BinaryReader paragraphReader(paragraphs.data);

    qsizetype textCursor = 0;

    for (qsizetype p = 0;
         p < paragraphs.elementCount;
         ++p)
    {
        const qsizetype offset = p * 36;

        PmwTextParagraph paragraph;

        paragraph.textOffset = textCursor;

        paragraph.characterCount =
            paragraphReader.u32(offset);

        paragraph.styleId =
            paragraphReader.u32(offset + 0x04);

        paragraph.defaultFontId =
            paragraphReader.u32(offset + 0x20);

        paragraph.initialSpanLength =
            paragraphReader.u32(offset + 0x08);

        paragraph.localFormattingRoot =
            paragraphReader.u32(offset + 0x0c);

        paragraph.initialFormattingRoot =
            paragraphReader.u32(offset + 0x1c);

        paragraph.initialFormatting =
            readFormattingChain(
                object.formattingData,
                paragraph.initialFormattingRoot
            );

        paragraph.localFormatting =
            readFormattingChain(
                object.formattingData,
                paragraph.localFormattingRoot
            );

        // Verify the reconstructed character spans.

        quint64 formattedCharacters =
            paragraph.initialSpanLength;

        for (const auto &entry :
            paragraph.localFormatting)
        {
            formattedCharacters += entry.spanLength;

            if (formattedCharacters >
                paragraph.characterCount)
            {
                throw std::runtime_error(
                    "Formatting exceeds paragraph length");
            }
        }

        if (formattedCharacters !=
            paragraph.characterCount)
        {
            throw std::runtime_error(
                "Formatting span count mismatch");
        }

        requireRecord(
            document,
            paragraph.styleId,
            0x20
        );

        const auto raw =
            paragraphReader.bytes(offset, 36);

        paragraph.rawData = QByteArray(
            raw.data(),
            raw.size()
        );

        if (paragraph.characterCount >
            object.text.size() - textCursor)
        {
            throw std::runtime_error(
                "Paragraph exceeds text length");
        }

        resolveParagraphFormatting(
            document,
            object,
            paragraph
        );

        textCursor += paragraph.characterCount;

        object.paragraphs.append(paragraph);
    }

    if (textCursor != object.text.size())
        throw std::runtime_error(
            "Paragraph character count mismatch");

    // Decode visual lines and their fragments.

    BinaryReader lineReader(lines.data);
    BinaryReader fragmentReader(fragments.data);

    textCursor = 0;

    qsizetype fragmentCursor = 0;

    for (qsizetype l = 0;
         l < lines.elementCount;
         ++l)
    {
        const qsizetype offset = l * 44;

        PmwTextLine line;

        line.textOffset = textCursor;

        line.characterCount =
            lineReader.u32(offset);

        const auto fragmentCount =
            lineReader.u32(offset + 0x04);

        line.baseline =
            lineReader.i32(offset + 0x08);

        line.metric1 =
            lineReader.i32(offset + 0x0c);

        line.metric2 =
            lineReader.i32(offset + 0x10);

        line.left =
            lineReader.i32(offset + 0x14);

        line.width =
            lineReader.i32(offset + 0x18);

        if (fragmentCount >
            fragments.elementCount - fragmentCursor)
        {
            throw std::runtime_error(
                "Line exceeds fragment array");
        }

        for (quint32 j = 0;
             j < fragmentCount;
             ++j)
        {
            const qsizetype f =
                fragmentCursor * 32;

            PmwTextFragment fragment;

            fragment.textOffset = textCursor;

            fragment.characterCount =
                fragmentReader.u32(f);

            fragment.kind =
                fragmentReader.u32(f + 0x04);

            fragment.x =
                fragmentReader.i32(f + 0x08);

            fragment.advance =
                fragmentReader.i32(f + 0x0c);

            fragment.metric1 =
                fragmentReader.i32(f + 0x10);

            fragment.metric2 =
                fragmentReader.i32(f + 0x14);

            fragment.metric3 =
                fragmentReader.i32(f + 0x18);

            fragment.metric4 =
                fragmentReader.i32(f + 0x1c);

            if (fragment.characterCount >
                object.text.size() - textCursor)
            {
                throw std::runtime_error(
                    "Fragment exceeds text length");
            }

            textCursor += fragment.characterCount;

            ++fragmentCursor;

            line.fragments.append(fragment);
        }

        if (textCursor - line.textOffset !=
            line.characterCount)
        {
            throw std::runtime_error(
                "Line character count mismatch");
        }

        object.lines.append(std::move(line));
    }

    if (textCursor != object.text.size())
        throw std::runtime_error(
            "Layout character count mismatch");

    if (fragmentCursor != fragments.elementCount)
        throw std::runtime_error(
            "Unused layout fragments");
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

    decodeTextLayout(
        document,
        object,
        layoutReader,
        resourceReader
    );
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


    constexpr double FixedPointToMm =
        25.4 / 65536.0;

    scene.landscape =
        pageReader.u16(0x04) == 1;

    scene.paperSizeMm = QSizeF(
        pageReader.u32(0x68) * FixedPointToMm,
        pageReader.u32(0x6c) * FixedPointToMm
    );

    if (scene.landscape)
        scene.paperSizeMm.transpose();

    scene.marginsMm = QMarginsF(
        pageReader.u32(0xc0) * FixedPointToMm,
        pageReader.u32(0xc4) * FixedPointToMm,
        pageReader.u32(0xc8) * FixedPointToMm,
        pageReader.u32(0xcc) * FixedPointToMm
    );

    if (scene.paperSizeMm.isEmpty())
        throw std::runtime_error(
            "Invalid physical paper dimensions");

            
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
