#include <avryj-printshop/pitchtest.h>
#include <QGuiApplication>
#include <QTemporaryDir>
#include <QFile>
#include <QPrinter>
#include <QTextStream>
#include <QPageLayout>
#include <cmath>
#include <stdexcept>
using namespace avryj_printshop;
namespace {
void check(bool b,const char *msg){if(!b)throw std::runtime_error(msg);}
template<class F>void rejects(F f,const char *msg){bool rejected=false;try{f();}catch(const std::exception&){rejected=true;}check(rejected,msg);}
void write(const QString &p,const QByteArray &data){QFile f(p);check(f.open(QIODevice::WriteOnly)&&f.write(data)==data.size(),"Write XML fixture");}
void run(){
    PitchSettings s;s.start=50;s.end=50;s.candidates=1;s.sizeMm={101.6,50.8};s.dpiX=600;s.dpiY=300;
    auto t=generatePitchTarget(s);check(t.image.size()==QSize(2400,600),"Independent DPI raster dimensions");check(std::abs(t.sizeMm.width()-s.sizeMm.width())<1e-9&&std::abs(t.sizeMm.height()-s.sizeMm.height())<1e-9,"Realized physical size");check(t.image.dotsPerMeterX()==23622&&t.image.dotsPerMeterY()==11811,"Independent pHYs density");
    const int x=t.image.width()-t.patternPixels,y=200;for(int i=0;i<120;++i)check(t.image.pixel(x+i,y)==(i%12<6?qRgb(0,0,0):qRgb(255,255,255)),"Optical sample-centered binary stripes");
    s.mechanical=true;t=generatePitchTarget(s);for(int i=0;i<120;++i)check(t.image.pixel(x+i,y)==(i%12==0?qRgb(0,0,0):qRgb(255,255,255)),"Mechanical thin lines");
    s.mechanical=false;s.color=true;t=generatePitchTarget(s);check(t.image.pixel(x,y)==qRgb(255,0,0)&&t.image.pixel(x+4,y)==qRgb(0,170,0)&&t.image.pixel(x+8,y)==qRgb(0,0,255),"Color phase stripes");
    s.color=false;s.horizontal=true;t=generatePitchTarget(s);check(t.image.size()==QSize(2400,600),"Orientation preserves independent axes");const int yy=t.image.height()-t.patternPixels;for(int i=0;i<60;++i)check(t.image.pixel(1200,yy+i)==(i%6<3?qRgb(0,0,0):qRgb(255,255,255)),"Horizontal lenses vary along Y");
    s.horizontal=false;auto fine=s;fine.start=50;fine.end=50.000001;fine.candidates=2;check(generatePitchTarget(fine).identicalAdjacentBands==1,"Detect indistinguishable sampled pitch candidates");s.start=50.25;s.end=50.35;s.candidates=11;check(std::abs(pitchCandidates(s).at(5)-50.30)<1e-10,"Candidate midpoint");auto rt=pitchSettingsFromJson(pitchSettingsJson(s));check(pitchSettingsJson(rt)==pitchSettingsJson(s),"Reproducible settings JSON");
    auto bad=s;bad.end=400;rejects([&]{generatePitchTarget(bad);},"Reject invalid pitch");bad=s;bad.dpiX=72;rejects([&]{generatePitchTarget(bad);},"Reject undersampling");bad=s;bad.sizeMm={1000,1000};rejects([&]{generatePitchTarget(bad);},"Reject excessive raster");
    const QRectF area(5,5,180,120);const auto r=pitchPlacement({100,50},area);check(r==QRectF(45,40,100,50),"Actual size centered");rejects([&]{pitchPlacement({181,50},area);},"Reject overflow instead of fitting");
    QTemporaryDir dir;check(dir.isValid(),"Temp directory");const auto project=dir.filePath("test.lentigram");write(dir.filePath("present.png"),"not decoded");write(project,"<project><opticalPitchTest><type>COLOR</type><startPitch>50.317</startPitch><endPitch>50.318</endPitch><horizontalResolution>600</horizontalResolution><verticalResolution>300</verticalResolution><width>7</width><height>4</height></opticalPitchTest><print><lensOrientation>HORIZONTAL</lensOrientation><image><files><file enabled='true'>present.png</file><file enabled='false'>missing.png</file><file enabled='true'>../outside.png</file></files></image></print></project>");
    const auto info=inspectLentigram(project);check(info.assets.size()==3&&info.assets[0].contains("present]")&&info.assets[1].contains("missing]")&&info.assets[2].contains("not checked"),"Read-only safe reference report");const auto imported=settingsFromLentigram(info,false);check(imported.color&&imported.horizontal&&imported.dpiX==600&&imported.dpiY==300&&std::abs(imported.sizeMm.width()-177.8)<1e-8,"Import observed schema");
    write(project,"<!DOCTYPE project [<!ENTITY x 'evil'>]><project>&x;</project>");rejects([&]{inspectLentigram(project);},"Reject DTD");write(project,"<project><print></project>");rejects([&]{inspectLentigram(project);},"Reject malformed XML");
    s=PitchSettings{};s.sizeMm={100,80};t=generatePitchTarget(s);QPrinter printer(QPrinter::HighResolution);printer.setOutputFormat(QPrinter::PdfFormat);printer.setOutputFileName(dir.filePath("test.pdf"));check(printer.setPageLayout(QPageLayout(QPageSize(QPageSize::Letter),QPageLayout::Portrait,QMarginsF(5,5,5,5),QPageLayout::Millimeter)),"PDF test page");printPitchTarget(printer,t);QFile pdf(dir.filePath("test.pdf"));check(pdf.open(QIODevice::ReadOnly)&&pdf.read(5)=="%PDF-","Direct pitch PDF output");
}
}
int main(int argc,char **argv){QGuiApplication app(argc,argv);try{run();return 0;}catch(const std::exception &e){QTextStream(stderr)<<e.what()<<'\n';return 1;}}
