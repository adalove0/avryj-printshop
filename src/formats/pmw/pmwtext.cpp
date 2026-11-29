#include "pmwdecode_p.h"
#include <avryj-printshop/pmwarrayreader.h>
#include <QStringDecoder>
#include <QSet>
#include <utility>

namespace avryj_printshop::pmw_detail {

static QList<PmwFormatEntry> readFormattingChain(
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

static QString readFontFamily(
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

static void applyTextAttribute(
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

    case PmwAttribute::TextOutlineMode:
        // Controlled specimens: 1 = hairline; all-ones = width-bearing.
        // Neither is an RGB value. Color semantics remain provisional.
        style.outlineMode = entry.value;
        style.outline = entry.value == 1 || entry.value == 0xffffffffu;
        style.outlineColor = Qt::black;
        // Width and relative mode are independent formatting attributes.
        // Initial chains in the XP controls and cigarette titles visit
        // width -> relative -> mode, so resetting either here erases the
        // decoded stroke. A disabled mode gates painting in textOutlineInset.
        break;
    case PmwAttribute::TextOutlineRelative:
        style.outlineRelative = entry.value == 1;
        break;
    case PmwAttribute::TextOutlineWidth:
        style.outlineWidthRaw = entry.value;
        break;
    default:
        // Paragraph geometry is handled by
        // the cached layout. Unknown attributes
        // remain available in the raw entries.
        break;
    }
}

static void resolveParagraphFormatting(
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

static void decodeTextLayout(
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

    // Named deformation records (observed Arch Up / Arch Down).
    // Keep the original payload; only the preset name is resolved here.
    if (layoutReader.size() >= 0x70) {
        object.textWarpId = layoutReader.u32(0x6c);
        if (object.textWarpId) {
            const auto &warp = requireRecord(document, object.textWarpId, 0x0e);
            object.textWarpData = warp.payload;
            const BinaryReader w(warp.payload);
            if (w.size() >= 0x90) {
                const auto size = w.u16(0x8e);
                if (size > 0 && size <= w.size() - 0x90) {
                    const auto name = w.bytes(0x90, size);
                    object.textWarpName = QString::fromLatin1(name.data(), name.size());
                    const auto zero = object.textWarpName.indexOf(QChar(u'\0'));
                    if (zero >= 0) object.textWarpName.truncate(zero);
                }
            }
        }
    }

    object.textResourceId =
        layoutReader.u32(0x02);

    const auto &resource = requireRecord(
        document,
        object.textResourceId,
        0x1e
    );

    BinaryReader resourceReader(resource.payload);

    // The two fitted cigarette titles carry a nonzero fixed-point
    // scale here. Ordinary text resources in the corpus have zero.
    // Horizontal fit is handled by the cached fragment advance.
    if (resourceReader.size() >= 0x20 &&
        resourceReader.u32(0x18) == 0x00010000) {
        const double scale = resourceReader.u32(0x14) / 65536.0;
        if (scale >= 0.01 && scale <= 100.0)
            object.textScaleY = scale;
    }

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

} // namespace avryj_printshop::pmw_detail
