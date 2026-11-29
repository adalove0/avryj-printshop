#include <QCoreApplication>
#include <QGuiApplication>
#include <QFontInfo>
#include <QRawFont>
#include "../../src/formats/pmw/pmwrender_p.h"
#include <memory>
#include <avryj-printshop/output.h>
#include <avryj-printshop/artwork.h>
#include <QFileInfo>
#include <QTextStream>
#include <QStringDecoder>
#include <avryj-printshop/pmwarrayreader.h>
#include <avryj-printshop/pmwreader.h>
#include <avryj-printshop/pmwscenereader.h>

static void hexDump(
    QTextStream &out,
    const QByteArray &data)
{
    constexpr qsizetype BytesPerLine = 16;

    for (qsizetype i = 0;
         i < data.size();
         i += BytesPerLine)
    {
        const auto chunk = data.mid(i, BytesPerLine);

        const auto hex =
            QString::fromLatin1(chunk.toHex(' '));

        QString ascii;

        for (const unsigned char byte : chunk)
        {
            ascii += (byte >= 32 && byte <= 126)
                ? QChar(byte)
                : QChar('.');
        }

        out << QString("%1  %2  |%3|\n")
            .arg(i, 6, 16, QChar('0'))
            .arg(hex, -47)
            .arg(ascii);
    }
}


static void inspectArrays(
    QTextStream &out,
    const avryj_printshop::PmwDocument &document)
{
    using avryj_printshop::PmwArrayReader;

    for (const auto &index : document.indexes)
    {
        for (const auto &record : index.records)
        {
            if (!PmwArrayReader::isDescriptor(record.type))
                continue;

            const auto array =
                PmwArrayReader::read(document, record.id);

            out << QString(
                "Array 0x%1 (type 0x%2)\n")
                .arg(array.descriptorId, 4, 16, QChar('0'))
                .arg(array.descriptorType, 2, 16, QChar('0'));

            out << "  Element size: "
                << array.elementSize << '\n';

            out << "  Element count: "
                << array.elementCount << '\n';

            out << "  Total bytes: "
                << array.data.size() << '\n';

            out << "  Unknown: "
                << array.unknown << '\n';

            out << "  Allocation parameter: "
                << array.allocationParameter << '\n';

            out << "  Blocks: ";

            for (const auto id : array.blockIds)
            {
                out << QString("0x%1 -> ")
                    .arg(id, 4, 16, QChar('0'));
            }

            out << "NULL\n\n";
        }
    }
}

static void extractText(
    QTextStream &out,
    const avryj_printshop::PmwDocument &document)
{
    using avryj_printshop::PmwArrayReader;

    for (const auto &index : document.indexes)
    {
        for (const auto &record : index.records)
        {
            if (record.type != 0x14)
                continue;

            const auto array =
                PmwArrayReader::read(document, record.id);

            if (array.elementSize != 2)
                throw std::runtime_error(
                    "Invalid UTF-16 element size");

            QStringDecoder decoder(
                QStringDecoder::Utf16LE
            );

            const QString text = decoder(array.data);

            if (decoder.hasError())
                throw std::runtime_error(
                    "Invalid UTF-16 text array");

            out << text << '\n';
        }
    }
}

static void inspectScene(
    QTextStream &out,
    const avryj_printshop::PmwDocument &document)
{
    using namespace avryj_printshop;

    const auto scene =
        PmwSceneReader::read(document);

    out << "Page: "
        << scene.pageSize.width() << " x "
        << scene.pageSize.height()
        << " (native units)\n";

    out << "Paper: "
        << scene.paperSizeMm.width() << " x "
        << scene.paperSizeMm.height() << " mm\n";

    out << "Canvas: "
        << scene.canvasSizeMm().width() << " x "
        << scene.canvasSizeMm().height() << " mm\n";

    out << "Margins (L/T/R/B): "
        << scene.marginsMm.left() << " / "
        << scene.marginsMm.top() << " / "
        << scene.marginsMm.right() << " / "
        << scene.marginsMm.bottom() << " mm\n";

    out << "Orientation: "
        << (scene.landscape
            ? "landscape"
            : "portrait")
        << '\n';

    out << "Objects: "
        << scene.objects.size() << "\n\n";

    auto printBounds = [&out](
        const QRectF &bounds)
    {
        out << "("
            << bounds.left() << ", "
            << bounds.top() << ") -> ("
            << bounds.right() << ", "
            << bounds.bottom() << ")\n";
    };

    for (const auto &object : scene.objects)
    {
        out << "Object: "
            << (object.type == PmwObjectType::Text
                ? "text" : object.type == PmwObjectType::Line ? "line" : "graphic")
            << '\n';

        out << "  Record: 0x"
            << QString::number(object.recordId, 16)
            << '\n';

        out << "  Scene offset: 0x"
            << QString::number(object.sceneOffset, 16)
            << '\n';

        out << "  Bounds: ";
        printBounds(object.bounds);

        out << "  Transformed bounds: ";
        printBounds(object.transformedBounds);

        out << "  Rotation: "
            << object.rotationRadians
            << " rad / "
            << object.rotationDegrees()
            << " deg\n";

        if (object.type == PmwObjectType::Text)
        {
            out << "  Text array: 0x"
                << QString::number(
                    object.textArrayId, 16)
                << '\n';

            out << "  Formatting array: 0x"
                << QString::number(
                    object.formattingArrayId, 16)
                << '\n';

            if (object.textWarpId)
                out << "  Text warp: " << object.textWarpName << " (record 0x"
                    << QString::number(object.textWarpId,16) << ")\n";
            out << "  Text length: "
                << object.text.size() << '\n';

            out << "  Text: "
                << object.text.left(80);

            if (object.text.size() > 80)
                out << "...";

            out << '\n';
        }

        out << "  Group depth: " << object.groupDepth << '\n';
        if (!object.vectorPath.isEmpty()) {
            out << "  Vector elements: " << object.vectorPath.elementCount() << '\n'
                << "  Fill kind: " << object.vectorFillKind << '\n'
                << "  Fill color: " << (object.vectorFill.isValid() ? object.vectorFill.name() : QString("none")) << '\n'
                << "  Stroke kind: " << object.vectorStrokeKind << '\n'
                << "  Raw stroke width: " << object.vectorStrokeWidthRaw << '\n'
                << "  Appearance supported: " << object.vectorAppearanceSupported << '\n';
        } else if (object.isMetafile) {
            out << "  Graphic: embedded WMF\n"
                << "  Metafile polygons: " << object.metafilePrimitives.size() << '\n'
                << "  Embedded bytes: " << object.embeddedImageData.size() << '\n';
            if (!object.graphicDecodeWarning.isEmpty()) out << "  " << object.graphicDecodeWarning << '\n';
        } else if (!object.image.isNull()) {
            out << "  Graphic: embedded raster\n"
                << "  Image dimensions: " << object.image.width() << " x " << object.image.height() << '\n'
                << "  Mirror X/Y: " << object.imageMirrorX << "/" << object.imageMirrorY << '\n';
        } else if (!object.headlineText.isEmpty()) {
            out << "  Headline: " << object.headlineText << " (" << object.headlineFont << ")\n"
                << "  Gradient stops: " << object.headlineGradientStops.size() << '\n'
                << "  Warp kind: " << object.headlineWarpKind << '\n'
                << "  Warp preset: " << object.headlineWarpPreset << '\n'
                << "  Font style fields: " << object.headlineWeightRaw << "/" << object.headlineSlantRaw << '\n'
                << "  Stroke fields: " << object.headlineStrokeKind << "/" << object.headlineStrokeWidthRaw << '\n'
                << "  Gradient angle (candidate radians): " << object.headlineGradientAngle << '\n'
                << "  Gradient span (candidate VIEW units): " << object.headlineGradientSpanRaw << '\n'
                << "  Secondary effect: " << object.headlineEffectKind << "/" << object.headlineEffectMode
                << " displacement=" << object.headlineEffectXRaw << "," << object.headlineEffectYRaw
                << " stops=" << object.headlineEffectStops.size() << '\n';
            for (const auto &stop : object.headlineGradientStops)
                out << "    " << stop.first << " " << stop.second.name() << '\n';
        } else if (object.type == PmwObjectType::Graphic) {
            out << "  Graphic: unsupported subtype\n";
        }

        out << '\n';
    }

    for (const auto type : scene.unhandledTypes)
    {
        out << "Unhandled object type: 0x"
            << QString::number(type, 16)
            << '\n';
    }

    for (const auto &warning : scene.warnings) out << "Warning: " << warning << '\n';

    out << "Trailing bytes: "
        << scene.trailingData.size() << '\n';
}

static void inspectLayout(
    QTextStream &out,
    const avryj_printshop::PmwDocument &document)
{
    using namespace avryj_printshop;

    const auto scene =
        PmwSceneReader::read(document);

    for (const auto &object : scene.objects)
    {
        if (object.type != PmwObjectType::Text)
            continue;

        out << "Text object: 0x"
            << QString::number(object.recordId, 16)
            << '\n';

        out << "Characters: "
            << object.text.size() << '\n';

        out << "Paragraphs: "
            << object.paragraphs.size() << '\n';

        out << "Lines: "
            << object.lines.size() << "\n\n";

        for (qsizetype p = 0;
             p < object.paragraphs.size();
             ++p)
        {
            const auto &paragraph =
                object.paragraphs[p];

            out << "Paragraph " << p
                << " | offset="
                << paragraph.textOffset
                << " count="
                << paragraph.characterCount
                << " style=0x"
                << QString::number(
                    paragraph.styleId, 16)
                << " initialLength="
                << paragraph.initialSpanLength
                << " initialRoot="
                << paragraph.initialFormattingRoot
                << " localRoot="
                << paragraph.localFormattingRoot
                << '\n';

                auto printFormatting =
                    [&out](const PmwFormatEntry &entry)
                {
                    out << "    entry=" << entry.index
                        << " attribute=0x"
                        << QString::number(entry.attribute, 16)
                        << " value=0x"
                        << QString::number(entry.value, 16)
                        << " auxiliary=0x"
                        << QString::number(
                            entry.auxiliaryValue, 16)
                        << " next=" << entry.nextIndex
                        << '\n';
                };

                out << "  Initial formatting:\n";

                for (const auto &entry :
                    paragraph.initialFormatting)
                {
                    printFormatting(entry);
                }

                out << "  Local formatting:\n";

                qsizetype cursor =
                    paragraph.textOffset +
                    paragraph.initialSpanLength;

                for (const auto &entry :
                    paragraph.localFormatting)
                {
                    out << "    Span: ["
                        << cursor << ", "
                        << cursor + entry.spanLength
                        << ")\n";

                    printFormatting(entry);

                    cursor += entry.spanLength;
                }

        }

        out << '\n';

        for (qsizetype l = 0;
             l < object.lines.size();
             ++l)
        {
            const auto &line = object.lines[l];

            out << "Line " << l
                << " | offset="
                << line.textOffset
                << " count="
                << line.characterCount
                << " baseline="
                << line.baseline
                << " left="
                << line.left
                << " width="
                << line.width
                << '\n';

            for (const auto &fragment :
                 line.fragments)
            {
                QString text = object.text.mid(
                    fragment.textOffset,
                    fragment.characterCount
                );

                text.replace('\n', "\\n");
                text.replace('\r', "\\r");

                out << "  kind="
                    << fragment.kind
                    << " offset="
                    << fragment.textOffset
                    << " count="
                    << fragment.characterCount
                    << " x="
                    << fragment.x
                    << " advance="
                    << fragment.advance
                    << " text=\"" << text << "\"\n";
            }

            out << '\n';
        }

        out << "Resolved text spans:\n";

        for (const auto &span : object.textSpans)
        {
            const auto &style = span.style;

            QString text = object.text.mid(
                span.textOffset,
                span.characterCount
            );

            text.replace('\n', "\\n");
            text.replace('\r', "\\r");

            out << "  [" << span.textOffset
                << ", "
                << span.textOffset +
                    span.characterCount
                << ") \"" << text << "\""
                << " font=\"" << style.fontFamily << "\""
                << " size=" << style.pointSize
                << "pt"
                << " color=" << style.color.name()
                << " bold=" << style.bold
                << " italic=" << style.italic
                << " underline=" << style.underline
                << " outline=" << style.outline
                << " outlineWidth=" << style.outlineWidthRaw
                << " scaleY=" << object.textScaleY
                << '\n';
        }

        out << '\n';

        out << "Formatting entries:\n";

        for (qsizetype offset = 0;
             offset < object.formattingData.size();
             offset += 20)
        {
            out << "  "
                << offset / 20
                << ": "
                << object.formattingData
                       .mid(offset, 20)
                       .toHex(' ')
                << '\n';
        }

        out << '\n';
    }
}

// Report the same font requests used by the painter. QRawFont reports the
// primary matched face, not every per-character fallback used in shaping.
static void inspectFonts(QTextStream &out, const avryj_printshop::PmwScene &scene)
{
    using namespace avryj_printshop::pmw_detail;
    auto report = [&](const QFont &font) {
        const QFontInfo info(font);
        const auto raw = QRawFont::fromFont(font);
        out << " request=\"" << font.family() << "\""
            << " weight=" << int(font.weight()) << " italic=" << font.italic()
            << " pixelSize=" << font.pixelSize()
            << " matched=\"" << info.family() << "\" style=\"" << info.styleName()
            << "\" matchedWeight=" << int(info.weight()) << " matchedItalic=" << info.italic()
            << " exactMatch=" << info.exactMatch()
            << " rawFamily=\"" << (raw.isValid() ? raw.familyName() : QString())
            << "\" rawStyle=\"" << (raw.isValid() ? raw.styleName() : QString())
            << "\" rawValid=" << raw.isValid() << '\n';
    };
    for (const auto &object : scene.objects) {
        for (const auto &span : object.textSpans) {
            out << "record=0x" << QString::number(object.recordId, 16)
                << " span=" << span.textOffset << "+" << span.characterCount
                << " stored=\"" << span.style.fontFamily << "\"";
            report(textRenderFont(span.style, object.textScaleY));
        }
        if (!object.headlineText.isEmpty()) {
            out << "record=0x" << QString::number(object.recordId,16)
                << " headline stored=\"" << object.headlineFont << "\"";
            report(headlineRenderFont(object));
            bool syntheticBold=false;
            headlineGlyphPath(object,&syntheticBold);
            out << "  vectorBoldFallback=" << syntheticBold << '\n';
        }
    }
}

int main(int argc, char *argv[])
{
    const bool calibration = argc >= 2 && QByteArray(argv[1]) == "--calibration";
    const bool convert = argc >= 3 && QByteArray(argv[2]) == "--convert";
    const bool needsGui = calibration || convert || (argc >= 3 && (QByteArray(argv[2]) == "--export" || QByteArray(argv[2]) == "--warnings" || QByteArray(argv[2]) == "--fonts"));
    std::unique_ptr<QCoreApplication> app;
    if (needsGui) {
        if (qEnvironmentVariableIsEmpty("QT_QPA_PLATFORM")) qputenv("QT_QPA_PLATFORM","offscreen");
        app = std::make_unique<QGuiApplication>(argc,argv);
    } else app = std::make_unique<QCoreApplication>(argc,argv);

    QCoreApplication::setApplicationName("avryj-printshop-cli");

    QTextStream out(stdout);
    QTextStream err(stderr);

    const auto args = app->arguments();

    if (args.size() < 2 || (!needsGui && args.size() > 3))
    {
        err << "usage: avryj-printshop-cli <file.sig> "
            "[record-id|--arrays|--text|--scene|--layout|--warnings|--fonts|--export output.{pdf,svg,png} [--dpi N] [--canvas] [--allow-approximate]]\n";
        err << "       avryj-printshop-cli --calibration output.{pdf,svg,png} [--dpi N]\n";
        err << "       avryj-printshop-cli <artwork> --convert output [--dpi N] [--size-mm WIDTH HEIGHT] [--allow-approximate]\n";
        return 1;
    }
    try
    {
        if (calibration) {
            avryj_printshop::OutputOptions options;
            if (args.size() == 5 && args[3] == "--dpi") {
                bool ok = false;
                options.dpi = args[4].toInt(&ok);
                if (!ok) throw std::runtime_error("Invalid DPI");
            } else if (args.size() != 3) {
                throw std::runtime_error("Expected --calibration output.{pdf,svg,png} [--dpi N]");
            }
            avryj_printshop::Output::save(args[2],avryj_printshop::Output::calibrationScene(),options);
            return 0;
        }
        if (convert) {
            using namespace avryj_printshop;
            if(args.size()<4)throw std::runtime_error("Expected conversion destination");
            auto a=Artwork::load(args[1]);ArtworkExport options;options.sizeMm=a.scene.paperSizeMm;options.keepPixels=a.isRaster();bool explicitSize=false;
            for(qsizetype i=4;i<args.size();++i){
                if(args[i]=="--dpi"&&i+1<args.size()){bool ok=false;options.dpi=args[++i].toInt(&ok);if(!ok)throw std::runtime_error("Invalid DPI");options.keepPixels=false;}
                else if(args[i]=="--size-mm"&&i+2<args.size()){bool x=false,y=false;const auto w=args[++i].toDouble(&x),h=args[++i].toDouble(&y);if(!x||!y)throw std::runtime_error("Invalid physical size");options.sizeMm={w,h};explicitSize=true;}
                else if(args[i]=="--allow-approximate")options.allowApproximate=true;
                else throw std::runtime_error("Unknown conversion option");
            }
            if(a.isRaster()&&!a.sizeFromMetadata&&!explicitSize)throw std::runtime_error("Unverified input density; pass --size-mm WIDTH HEIGHT");
            if(QFileInfo::exists(args[3]))throw std::runtime_error("Conversion destination exists");
            for(const auto &n:a.conversionNotes(QFileInfo(args[3]).suffix().toLower()))err<<"Note: "<<n<<'\n';
            exportArtwork(args[3],a,options);return 0;
        }
        const auto document =
            avryj_printshop::PmwReader::read(args[1]);

        if (needsGui) {
            using namespace avryj_printshop;
            const auto scene = PmwSceneReader::read(document);
            if (args[2] == "--fonts" && args.size() == 3) {
                inspectFonts(out, scene);
                return 0;
            }
            if (args[2] == "--warnings" && args.size() == 3) {
                for (const auto &warning : Output::warnings(scene)) out << warning << '\n';
                return 0;
            }
            if (args[2] != "--export" || args.size() < 4) throw std::runtime_error("Expected export destination");
            OutputOptions options;
            for (qsizetype i=4; i<args.size(); ++i) {
                if (args[i] == "--canvas") options.area = OutputArea::Canvas;
                else if (args[i] == "--allow-approximate") options.allowApproximate = true;
                else if (args[i] == "--dpi" && i+1 < args.size()) {
                    bool ok = false; options.dpi = args[++i].toInt(&ok);
                    if (!ok) throw std::runtime_error("Invalid DPI");
                } else throw std::runtime_error("Unknown export option");
            }
            if (options.allowApproximate)
                for (const auto &warning : Output::warnings(scene)) err << "Warning: " << warning << '\n';
            Output::save(args[3],scene,options);
            return 0;
        }

        if (args.size() == 3)
        {
            if (args[2] == "--layout")
            {
                inspectLayout(out, document);
                return 0;
            }

            if (args[2] == "--scene")
            {
                inspectScene(out, document);
                return 0;
            }

            if (args[2] == "--arrays")
            {
                inspectArrays(out, document);
                return 0;
            }

            if (args[2] == "--text")
            {
                extractText(out, document);
                return 0;
            }

            bool ok = false;
            const auto id = args[2].toUInt(&ok, 16);
            if (!ok)
            {
                err << "Invalid hexadecimal record ID\n";
                return 1;
            }

            for (const auto &index : document.indexes)
            {
                for (const auto &record : index.records)
                {
                    if (record.id != id)
                        continue;

                    out << "Record: 0x"
                        << QString::number(record.id, 16)
                        << "\nType: 0x"
                        << QString::number(record.type, 16)
                        << "\nSize: "
                        << record.size << "\n\n";

                    hexDump(out, record.payload);
                    return 0;
                }
            }

            err << "Record not found\n";
            return 1;
        }
        out << "Stream size: "
            << document.rawData.size() << '\n';

        out << "Declared size: "
            << document.declaredSize << '\n';

        qsizetype totalRecords = 0;

        for (const auto &index : document.indexes)
        {
            out << "\nIndex @ 0x"
                << QString::number(index.offset, 16)
                << " (" << index.records.size()
                << " records)\n";

            for (const auto &record : index.records)
            {
                out << QString(
                    "type=%1 id=%2 offset=%3 size=%4\n")
                    .arg(record.type, 2, 16, QChar('0'))
                    .arg(record.id, 4, 16, QChar('0'))
                    .arg(record.offset, 6, 16, QChar('0'))
                    .arg(record.size);
            }

            totalRecords += index.records.size();
        }

        out << "\nTotal records: "
            << totalRecords << '\n';

        return 0;
    }
    catch (const std::exception &exception)
    {
        err << "Error: " << exception.what() << '\n';
        return 1;
    }
}
