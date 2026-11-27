#include <printworks/output.h>
#include <printworks/pmwreader.h>
#include <printworks/pmwscenereader.h>
#include <QGuiApplication>
#include <QTemporaryDir>
#include <QFile>
#include <QDirIterator>
#include <QFileInfo>
#include <QTextStream>
#include <stdexcept>

using namespace printworks;
namespace {
void check(bool value, const char *message) {
    if (!value) throw std::runtime_error(message);
}
void synthetic() {
    PmwScene scene;
    scene.paperSizeMm = QSizeF(215.9,279.4);
    scene.pageSize = QSizeF(14400,18900);
    scene.marginsMm = QMarginsF(6.35,6.35,6.35,6.35);
    PmwSceneObject square;
    square.bounds = QRectF(1800,1800,1800,1800);
    square.transformedBounds = square.bounds;
    square.vectorPath.addRect(square.bounds);
    square.vectorBrush = QBrush(Qt::black);
    square.vectorFill = Qt::black;
    scene.objects.append(square);
    OutputOptions options;
    options.dpi=300;
    auto img=Output::raster(scene,options);
    check(img.size()==QSize(2550,3300),"Letter raster dimensions");
    check(img.pixelColor(376,376)==QColor(Qt::black),"Paper margin and object placement");
    check(img.pixelColor(674,674)==QColor(Qt::black),"One-inch square interior");
    check(img.pixelColor(676,676)==QColor(Qt::white),"One-inch square exterior");
    options.area=OutputArea::Canvas;
    img=Output::raster(scene,options);
    check(img.size()==QSize(2400,3150),"Canvas raster dimensions");
    check(img.pixelColor(301,301)==QColor(Qt::black),"Canvas origin");
    QTemporaryDir temp;
    check(temp.isValid(),"Temporary directory");
    for (const auto ext : {"png","pdf","svg"}) {
        auto path=temp.filePath(QString("test.")+ext);
        Output::save(path,scene,options);
        QFile file(path);
        check(file.open(QIODevice::ReadOnly) && file.size()>100,"Export output exists");
        const auto bytes=file.readAll();
        if (QByteArray(ext)=="pdf") check(bytes.startsWith("%PDF-"),"PDF signature");
        if (QByteArray(ext)=="svg") check(bytes.contains("<svg"),"SVG signature");
        if (QByteArray(ext)=="png") check(QImage(path).size()==img.size(),"PNG round trip");
    }
    scene.warnings << "Intentional test warning";
    bool rejected=false;
    try { Output::raster(scene,options); } catch (const std::exception &) { rejected=true; }
    check(rejected,"Approximate output must require consent");
    options.allowApproximate=true;
    check(!Output::raster(scene,options).isNull(),"Explicit approximate output");
    rejected=false;
    try { PmwReader::parse(QByteArray("invalid")); } catch (const std::exception &) { rejected=true; }
    check(rejected,"Malformed input must fail");
}
int corpus(const QString &root) {
    QTextStream out(stdout),err(stderr);
    QDirIterator it(root,{"*.sig","*.SIG"},QDir::Files,QDirIterator::Subdirectories);
    int count=0,failed=0;
    while (it.hasNext()) {
        const auto path=it.next(); ++count;
        try {
            const auto scene=PmwSceneReader::read(PmwReader::read(path));
            OutputOptions options; options.dpi=36; options.allowApproximate=true;
            const auto image=Output::raster(scene,options);
            check(!image.isNull(),"Preview raster is null");
            out << "PASS " << path << '\n';
        } catch (const std::exception &e) {
            ++failed; err << "FAIL " << path << ": " << e.what() << '\n';
        }
    }
    out << count-failed << "/" << count << " corpus files passed\n";
    if (!count) { out << "No local .sig fixtures; corpus test skipped\n"; return 77; }
    return failed ? 1 : 0;
}
}
int main(int argc,char **argv) {
    QGuiApplication app(argc,argv);
    try {
        if (app.arguments().size()>1) return corpus(app.arguments().at(1));
        synthetic();
        return 0;
    } catch (const std::exception &e) { QTextStream(stderr) << e.what() << '\n'; return 1; }
}
