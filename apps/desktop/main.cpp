#include <QApplication>
#include <QMainWindow>
#include <QLabel>
#include <QImageReader>
#include <QImageWriter>
#include <QPrinterInfo>
#include <QDebug>

namespace printworks {
    void initialize();
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    printworks::initialize();

    qInfo() << "Qt version:"
            << qVersion();

    qInfo() << "Platform:"
            << QApplication::platformName();

    qInfo() << "Readable formats:"
            << QImageReader::supportedImageFormats();

    qInfo() << "Writable formats:"
            << QImageWriter::supportedImageFormats();

    qInfo() << "Available printers:"
            << QPrinterInfo::availablePrinterNames();

    QMainWindow window;

    auto *label = new QLabel(
        "the rotated red b incident\n"
        "engineering department"
    );

    label->setAlignment(Qt::AlignCenter);

    window.setCentralWidget(label);
    window.setWindowTitle("Printworks");
    window.resize(800, 600);
    window.show();

    return app.exec();
}
