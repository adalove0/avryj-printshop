#include <QCoreApplication>
#include <QTextStream>
#include <QStringDecoder>
#include <printworks/pmwarrayreader.h>
#include <printworks/pmwreader.h>
#include <printworks/pmwscenereader.h>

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
    const printworks::PmwDocument &document)
{
    using printworks::PmwArrayReader;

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
    const printworks::PmwDocument &document)
{
    using printworks::PmwArrayReader;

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
    const printworks::PmwDocument &document)
{
    using namespace printworks;

    const auto scene =
        PmwSceneReader::read(document);

    out << "Page: "
        << scene.pageSize.width() << " x "
        << scene.pageSize.height()
        << " (native units)\n";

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
                ? "text" : "graphic")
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

            out << "  Text length: "
                << object.text.size() << '\n';

            out << "  Text: "
                << object.text.left(80);

            if (object.text.size() > 80)
                out << "...";

            out << '\n';
        }

        if (object.type == PmwObjectType::Graphic)
        {
            if (object.image.isNull())
            {
                out << "  Graphic: unsupported subtype\n";
            }
            else
            {
                out << "  Graphic: embedded raster\n";

                out << "  Metadata record: 0x"
                    << QString::number(
                        object.imageMetadataId, 16)
                    << '\n';

                out << "  Image record: 0x"
                    << QString::number(
                        object.imageDataId, 16)
                    << '\n';

                out << "  Image dimensions: "
                    << object.image.width()
                    << " x "
                    << object.image.height()
                    << " px\n";

                out << "  Alpha channel: "
                    << (object.image.hasAlphaChannel()
                        ? "yes" : "no")
                    << '\n';
            }
        }

        out << '\n';
    }

    for (const auto type : scene.unhandledTypes)
    {
        out << "Unhandled object type: 0x"
            << QString::number(type, 16)
            << '\n';
    }

    out << "Trailing bytes: "
        << scene.trailingData.size() << '\n';
}

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);

    QTextStream out(stdout);
    QTextStream err(stderr);

    const auto args = app.arguments();

    if (args.size() != 2 && args.size() != 3)
    {
        err << "usage: printworks-cli <file.sig> "
            "[record-id|--arrays|--text]\n";
        return 1;
    }
    try
    {
        const auto document =
            printworks::PmwReader::read(args[1]);
    
        if (args.size() == 3)
        {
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
