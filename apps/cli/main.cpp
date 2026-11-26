#include <QCoreApplication>
#include <QTextStream>

#include <printworks/pmwreader.h>

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);

    QTextStream out(stdout);
    QTextStream err(stderr);

    const auto args = app.arguments();

    if (args.size() != 2)
    {
        err << "usage: printworks-cli <file.sig>\n";
        return 1;
    }

    try
    {
        const auto document =
            printworks::PmwReader::read(args[1]);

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
