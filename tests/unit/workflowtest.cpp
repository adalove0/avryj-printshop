#include <avryj-printshop/artwork.h>
#include "../../apps/desktop/printerprofiles.h"
#include <limits>
#include <avryj-printshop/sheet.h>
#include <QGuiApplication>
#include <QFile>
#include <QTemporaryDir>
#include <QImageWriter>
#include <QPainter>
#include <QPrinter>
#include <QTextStream>
#include <QtEndian>
#include <cmath>
#include <stdexcept>
using namespace avryj_printshop;
namespace {
void check(bool b,const char *why){if(!b)throw std::runtime_error(why);}
void closeTo(double a,double b,double e,const char *why){check(std::abs(a-b)<=e,why);}
void rasterRoundtrip() {
    QTemporaryDir d;check(d.isValid(),"Temp directory");
    QImage image(120,60,QImage::Format_RGBA8888);image.fill(QColor(25,55,95,128));image.setPixelColor(15,15,QColor(250,35,100,255));image.setColorSpace(QColorSpace(QColorSpace::SRgb));
    image.setDotsPerMeterX(11811);image.setDotsPerMeterY(23622);
    const auto source=d.filePath("source.png");check(image.save(source),"Write fixture PNG");
    auto a=Artwork::load(source);check(a.isRaster()&&a.sizeFromMetadata,"Read explicit PNG physical density");
    closeTo(a.scene.paperSizeMm.width(),120000.0/11811,1e-8,"Physical width");closeTo(a.scene.paperSizeMm.height(),60000.0/23622,1e-8,"Physical height");
    ArtworkExport o;o.sizeMm=a.scene.paperSizeMm;o.keepPixels=true;
    const auto target=d.filePath("result.png");exportArtwork(target,a,o);auto b=Artwork::load(target);
    check(b.pixels.size()==image.size(),"Keep pixel dimensions");check(b.pixels.colorSpace().isValid(),"PNG ICC retained");
    check(b.pixels.pixelColor(0,0)==image.pixelColor(0,0)&&b.pixels.pixelColor(15,15)==image.pixelColor(15,15),"PNG sample and alpha retention");
    check(b.pixels.dotsPerMeterX()==11811&&b.pixels.dotsPerMeterY()==23622,"Independent density retained");
    o.assignSource=QColorSpace(QColorSpace::AdobeRgb);exportArtwork(d.filePath("assigned.png"),a,o);
    auto assigned=Artwork::load(d.filePath("assigned.png"));check(assigned.pixels.pixelColor(0,0)==image.pixelColor(0,0),"Profile assignment preserves samples");
    o.assignSource={};o.convertTo=QColorSpace(QColorSpace::AdobeRgb);exportArtwork(d.filePath("converted.png"),a,o);auto converted=Artwork::load(d.filePath("converted.png"));check(converted.pixels.colorSpace().isValid(),"Converted profile present");check(converted.pixels.pixelColor(15,15)!=image.pixelColor(15,15),"Profile conversion transforms sample values");o.convertTo={};
    bool rejected=false;try{exportArtwork(source,a,o);}catch(const std::exception&){rejected=true;}check(rejected,"Protect input file");
    o.sizeMm={50.8,25.4};o.keepPixels=false;o.dpi=100;check(exportPixelSize(a,o)==QSize(200,100),"Explicit output dimensions");
    exportArtwork(d.filePath("resized.png"),a,o);check(QImage(d.filePath("resized.png")).size()==QSize(200,100),"Resized PNG dimensions");
    o.sizeMm={5000,5000};o.dpi=9600;rejected=false;try{exportPixelSize(a,o);}catch(const std::exception&){rejected=true;}check(rejected,"Oversized raster refused");
    // Remove only pHYs (the remaining chunks keep their own valid CRCs).
    QFile f(source);check(f.open(QIODevice::ReadOnly),"Read PNG bytes");const auto raw=f.readAll();QByteArray stripped=raw.left(8);qsizetype p=8;
    while(p+12<=raw.size()){const auto n=qFromBigEndian<quint32>(raw.constData()+p);const qsizetype total=qsizetype(n)+12;if(total>raw.size()-p)break;if(raw.mid(p+4,4)!="pHYs")stripped+=raw.mid(p,total);p+=total;}
    QFile untagged(d.filePath("untagged.png"));check(untagged.open(QIODevice::WriteOnly)&&untagged.write(stripped)==stripped.size(),"Write PNG without pHYs");untagged.close();check(!Artwork::load(untagged.fileName()).sizeFromMetadata,"Missing density never treated as explicit");
    if(QImageWriter::supportedImageFormats().contains("jpeg")) {o.sizeMm=a.scene.paperSizeMm;o.keepPixels=true;o.dpi=300;exportArtwork(d.filePath("out.jpg"),a,o);const auto jpeg=QImage(d.filePath("out.jpg"));check(!jpeg.isNull()&&!jpeg.hasAlphaChannel(),"JPEG flattens alpha");
        const auto imported=Artwork::load(d.filePath("out.jpg"));check(imported.sizeFromMetadata,"Read explicit JPEG density");
        closeTo(imported.scene.paperSizeMm.width(),a.scene.paperSizeMm.width(),0.03,"JPEG physical width");
        closeTo(imported.scene.paperSizeMm.height(),a.scene.paperSizeMm.height(),0.03,"JPEG physical height");
        QFile jpg(d.filePath("out.jpg"));check(jpg.open(QIODevice::ReadOnly),"Read JPEG bytes");auto data=jpg.readAll();const auto marker=data.indexOf(QByteArray("JFIF\0",5));check(marker>=0,"JPEG contains JFIF");data[marker+7]=char(0);
        QFile aspect(d.filePath("aspect-only.jpg"));check(aspect.open(QIODevice::WriteOnly)&&aspect.write(data)==data.size(),"Write aspect-only JPEG");aspect.close();check(!Artwork::load(aspect.fileName()).sizeFromMetadata,"Aspect ratio is not absolute density");}
}
void profileRoundtrip(){
    using namespace desktop;
    QTemporaryDir dir;check(dir.isValid(),"Profile test directory");
    const auto path=dir.filePath("profiles.ini");
    PrinterProfile p{"Glossy / Letter",OutputArea::Canvas,{PrintAnchor::Custom,{12.345,-4.567},0.75},"Driver settings are advisory"};
    {QSettings settings(path,QSettings::IniFormat);check(writePrinterProfiles(settings,{p}),"Save profile");}
    QSettings settings(path,QSettings::IniFormat);auto saved=readPrinterProfiles(settings);
    check(saved.size()==1&&saved.first().name==p.name&&saved.first().driverNotes==p.driverNotes,"Profile reload");
    check(saved.first().placement.anchor==PrintAnchor::Custom&&saved.first().area==OutputArea::Canvas,"Profile enums");
    closeTo(saved.first().placement.offsetMm.x(),12.345,1e-9,"Profile x in mm");
    closeTo(saved.first().placement.offsetMm.y(),-4.567,1e-9,"Profile y in mm");
    closeTo(saved.first().placement.scale,0.75,1e-9,"Profile scale persisted");
    check(!writePrinterProfiles(settings,{p,p}),"Reject duplicate profile names");
    auto invalid=p;invalid.placement.offsetMm.setX(std::numeric_limits<double>::infinity());
    check(!writePrinterProfiles(settings,{invalid}),"Reject invalid offsets");
    check(readPrinterProfiles(settings).size()==1,"Rejected write retains previous list");
    auto entries=settings.value("printing/profilesV1").toList();entries.append(QVariantMap{{"name","bad"},{"area",9},{"anchor",0},{"xMm",0},{"yMm",0}});settings.setValue("printing/profilesV1",entries);
    check(readPrinterProfiles(settings).size()==1,"Skip invalid persisted entry");
    p.driverNotes="Updated";check(writePrinterProfiles(settings,{p}),"Update saved profile");
    check(readPrinterProfiles(settings).first().driverNotes=="Updated","Profile edits persist");
    check(writePrinterProfiles(settings,{}),"Remove profile");check(readPrinterProfiles(settings).isEmpty(),"Profile removal persists");
}
void sheetGeometry(){
    const QRectF page(5,8,100,150);auto scene=Output::compactCalibrationScene();
    SheetItem item{"test",scene,QRectF(5,8,25,25)};
    auto copies=fillSheet(item.rectMm.size(),page,5);check(copies.size()==15,"Grid copy count");
    QList<SheetItem> items;for(const auto &r:copies){auto i=item;i.rectMm=r;items.append(i);}check(validateSheet(items,page,false).isEmpty(),"Grid fits");
    items[0].rectMm.moveLeft(0);check(!validateSheet(items,page,false).isEmpty(),"Reject clipping by default");check(validateSheet(items,page,true).isEmpty(),"Allow clipping explicitly");
    check(arrangeSheet(items,page,5,false),"Arrange without changing dimensions");check(items[0].rectMm.size()==QSizeF(25,25),"Arrange preserves size");
    for(auto &i:items)i.rectMm.setSize({80,80});check(!arrangeSheet(items,page,5,false),"Cannot arrange oversized items without scaling");check(items[0].rectMm.size()==QSizeF(80,80),"Failed arrange atomic");
    check(arrangeSheet(items,page,5,true),"Fit shrinks sheet");check(validateSheet(items,page,false).isEmpty(),"Fitted sheet inside printable area");check(items[0].rectMm.width()<80,"Fit explicit shrink");
    QImage img(110,160,QImage::Format_RGB32);img.fill(Qt::white);QPainter p(&img);QList<SheetItem> one{item};paintSheet(p,one,page,1,1);p.end();check(img.pixelColor(10,10)==QColor(Qt::black)&&img.pixelColor(2,2)==QColor(Qt::white),"Sheet placement uses mm");
    QTemporaryDir d;check(d.isValid(),"Sheet temporary directory");QPrinter printer(QPrinter::HighResolution);printer.setOutputFormat(QPrinter::PdfFormat);printer.setOutputFileName(d.filePath("sheet.pdf"));
    check(printer.setPageLayout(QPageLayout(QPageSize(QPageSize::Letter),QPageLayout::Portrait,QMarginsF(5,5,5,5),QPageLayout::Millimeter)),"Sheet PDF page setup");
    printSheet(printer,one,false,false);QFile pdf(d.filePath("sheet.pdf"));check(pdf.open(QIODevice::ReadOnly)&&pdf.read(5)=="%PDF-","Sheet PDF print path");
    OutputOptions opts;opts.dpi=100;opts.area=OutputArea::Canvas;opts.targetSizeMm={50.8,25.4};const auto stretched=Output::raster(scene,opts);check(stretched.size()==QSize(200,100),"Explicit vector raster size");check(stretched.pixelColor(190,90)==QColor(Qt::black),"Vector content scales with target");
}
}
int main(int argc,char **argv){QGuiApplication app(argc,argv);try{rasterRoundtrip();sheetGeometry();profileRoundtrip();return 0;}catch(const std::exception &e){QTextStream(stderr)<<e.what()<<'\n';return 1;}}
