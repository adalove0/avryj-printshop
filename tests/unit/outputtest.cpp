#include <avryj-printshop/output.h>
#include <avryj-printshop/printlayout.h>
#include <QPainter>
#include <QPrinter>
#include <cmath>
#include <limits>
#include <avryj-printshop/pmwreader.h>
#include <avryj-printshop/pmwscenereader.h>
#include "../../src/formats/pmw/pmwwmf.h"
#include "../../src/formats/pmw/pmwwarp_p.h"
#include "../../src/formats/pmw/pmwrender_p.h"
#include <QGuiApplication>
#include <QTemporaryDir>
#include <QFile>
#include <QDirIterator>
#include <QFileInfo>
#include <QTextStream>
#include <stdexcept>

using namespace avryj_printshop;
namespace {
void check(bool value, const char *message) {
    if (!value) throw std::runtime_error(message);
}
void syntheticWmf() {
    // Placeable WMF with a red triangle and a null pen.
    const auto data=QByteArray::fromHex(
        "d7cdc69a000000000000640064006400000000000000"
        "0100090000033700000002000a0000000000"
        "050000000b0200000000050000000c0264006400"
        "08000000fa0205000000000000000000"
        "07000000fc020000ff0000000000"
        "040000002d010000040000002d010100"
        "0a00000024030300000000006400000032006400"
        "030000000000");
    const QRectF target(10,20,200,300);
    const auto primitives=pmw_detail::decodeWmf(data,target);
    check(primitives.size()==1,"WMF polygon count");
    check(primitives[0].brush.color()==QColor(Qt::red),"WMF RGB brush");
    check(primitives[0].pen.style()==Qt::NoPen,"WMF null pen");
    check(primitives[0].path.boundingRect()==target,"WMF window mapping");
    bool rejected=false;
    try { pmw_detail::decodeWmf(data.chopped(1),target); }
    catch (const std::exception &) { rejected=true; }
    check(rejected,"Truncated WMF must fail");
}
void syntheticArch() {
    QPainterPath source;
    source.setFillRule(Qt::OddEvenFill);
    source.addRect(QRectF(0,0,1000,1000));
    source.addRect(QRectF(400,400,200,200));
    const auto up = pmw_detail::archPath(source,QRectF(0,0,1000,1000),true,0.30);
    const auto down = pmw_detail::archPath(source,QRectF(0,0,1000,1000),false,0.30);
    check(up.contains(QPointF(500,50)),"Arch Up lifts center");
    check(!up.contains(QPointF(10,50)),"Arch Up lowers edge relative to center");
    check(down.contains(QPointF(10,50)),"Arch Down lifts edge");
    check(!down.contains(QPointF(500,50)),"Arch Down lowers center");
    check(!up.contains(QPointF(500,350)),"Arch retains interior hole");
}
void syntheticRecordedArch() {
    QByteArray raw(0x90, '\0');
    auto put16=[&](int o,quint16 v) { qToLittleEndian(v,raw.data()+o); };
    auto put32=[&](int o,qint32 v) { qToLittleEndian(v,raw.data()+o); };
    put16(0,140); put16(2,1); put16(0x4a,0);
    const int points[]={0,0,300,700,700,700,1000,0};
    for (int i=0;i<8;++i) put32(0x0a+i*4,points[i]);
    put32(0x4e,1000); put32(0x52,1000);
    put32(0x56,0); put32(0x5a,1000 | (2<<16));
    pmw_detail::EnvelopeEdge top,bottom;
    check(pmw_detail::readArchEnvelope(raw,false,top,bottom),"Recorded arch decode");
    check(std::abs(top.yAt(0.5)-0.525)<1e-5,"Cubic midpoint");
    check(std::abs(bottom.yAt(0.5)-1)<1e-5,"Straight bottom");
    QPainterPath path;
    path.addRect(QRectF(0,0,1000,1000));
    const auto warped=pmw_detail::recordedArchPath(path,QRectF(0,0,1000,1000),raw,false);
    check(!warped.contains(QPointF(500,200)),"Arch Down compresses top at center");
    check(warped.contains(QPointF(500,800)),"Arch Down retains lower region");
    const auto taper=pmw_detail::taperedHeadlinePath(path,QRectF(0,0,1000,1000));
    check(!taper.contains(QPointF(100,200)),"Taper shortens left");
    check(taper.contains(QPointF(900,200)),"Taper preserves taller right");
    check(!taper.contains(QPointF(100,800)),"Taper shortens left symmetrically");
    check(taper.contains(QPointF(100,300)) && taper.contains(QPointF(100,700)),
          "Taper retains both sides of left centerline");
    check(taper.contains(QPointF(900,200)) && taper.contains(QPointF(900,800)),
          "Taper retains both sides of taller right");
    check(taper.contains(QPointF(10,500)),"Taper preserves centerline");
    const auto taper59=pmw_detail::taperedHeadlinePath(path,QRectF(0,0,1000,1000),0.30,false,0.95);
    check(!taper59.contains(QPointF(100,300)) && taper59.contains(QPointF(100,325)),
          "Preset 59 candidate has shorter left edge");
    check(taper59.contains(QPointF(900,65)) && !taper59.contains(QPointF(900,50)),
          "Preset 59 candidate has reduced tall edge");
    check(taper59.contains(QPointF(100,500)) && taper59.contains(QPointF(900,500)),
          "Preset 59 candidate preserves centerline");
    put32(0x12,2000);
    check(!pmw_detail::readArchEnvelope(raw,false,top,bottom),"Invalid control point rejected");
    raw.fill('\0');
    put16(0,140); put16(2,1); put16(0x4a,2);
    put32(0x12,1000); put32(0x16,0x6c610000);
    const int bottomPoints[]={1000,1000,700,300,300,300,0,1000};
    for (int i=0;i<8;++i) put32(0x4e + i * 4,bottomPoints[i]);
    check(pmw_detail::readArchEnvelope(raw,true,top,bottom),"New Arch Up selector and straight Y low word");
    check(std::abs(top.yAt(0.5))<1e-5 && std::abs(bottom.yAt(0.5)-0.475)<1e-5,
          "New arch retains recorded active coordinates");
}
void syntheticHeadlineDepth() {
    PmwSceneObject object;
    object.bounds=QRectF(0,0,7200,3600);
    object.headlineEffectKind=1; object.headlineEffectMode=5;
    object.headlineEffectScalar=0.125; object.headlineEffectXRaw=-1413;
    object.headlineEffectStops={{0,QColor(Qt::red)},{1,QColor(Qt::white)}};
    auto delta=pmw_detail::headlineDepthDelta(object);
    check(delta==QPointF(-441.5625,0),"Mode 1/5 depth candidate absolute displacement");
    auto face=pmw_detail::headlineFaceBounds(object);
    check(face.left()==441.5625 && face.right()==7200,"Left depth reserves space inside object");
    check(face.translated(delta).left()==0,"Extruded left face fits combined rectangle");
    object.bounds.setWidth(14400);
    check(pmw_detail::headlineDepthDelta(object)==delta,"Double width retains absolute displacement");
    object.headlineEffectXRaw=0; object.headlineEffectYRaw=-1060;
    delta=pmw_detail::headlineDepthDelta(object);
    face=pmw_detail::headlineFaceBounds(object);
    check(delta.y()>0 && face.bottom()+delta.y()==object.bounds.bottom(),"Downward depth reserves bottom");
    object.headlineEffectKind=0;
    check(pmw_detail::headlineFaceBounds(object)==object.bounds,"Disabled depth leaves bounds unchanged");
    object.headlineWeightRaw=1; object.headlineSlantRaw=2;
    const auto font=pmw_detail::headlineRenderFont(object);
    check(font.weight()==QFont::Bold && font.italic(),"Headline bold and italic controls");
}
void syntheticHeadlineBold() {
    QPainterPath regular;
    regular.setFillRule(Qt::OddEvenFill);
    regular.addRect(0,0,1000,1000);
    regular.addRect(300,300,400,400);
    bool applied=false;
    const auto synthetic=pmw_detail::headlineBoldFallback(regular,regular,&applied);
    check(applied,"Identical vector paths trigger headline bold fallback");
    check(synthetic.boundingRect().width()>regular.boundingRect().width(),"Bold expands outer contour");
    check(synthetic.contains(QPointF(310,500)),"Bold expands into counter edge");
    check(!synthetic.contains(QPointF(500,500)),"Bold retains counter interior");
    QPainterPath distinct;
    distinct.addRect(0,0,1050,1000);
    check(pmw_detail::headlineBoldFallback(distinct,regular,&applied)==distinct && !applied,
          "Distinct native bold path is not emboldened again");
    PmwSceneObject object;
    object.headlineFont=QStringLiteral("Comic Sans MS");
    object.headlineText=QStringLiteral("HOOH");
    for (const int slant : {0,2}) {
        object.headlineSlantRaw=slant;
        object.headlineWeightRaw=0;
        const auto normal=pmw_detail::headlineGlyphPath(object,&applied);
        check(!normal.isEmpty() && !applied,"Regular headline uses native path");
        object.headlineWeightRaw=1;
        const auto bold=pmw_detail::headlineGlyphPath(object);
        check(!bold.isEmpty() && bold!=normal,"Bold request produces different vector geometry");
    }
}
void syntheticOutlineGeometry() {
    PmwSceneObject object;
    object.bounds=QRectF(0,0,7200,3600);
    object.headlineStrokeColor=Qt::black;
    object.headlineStrokeKind=2; object.headlineStrokeWidthRaw=3;
    check(std::abs(pmw_detail::headlineOutlineInset(object)-3600.0*8/291)<1e-8,
          "Measured headline preset 2/3 border inset");
    object.headlineStrokeWidthRaw=1;
    check(pmw_detail::headlineOutlineInset(object)<25,"Thin headline outline");
    object.headlineStrokeKind=17;
    check(pmw_detail::headlineOutlineInset(object)==0,"Edge preset not treated as conventional inset");
    PmwTextStyle style; style.outline=true; style.outlineMode=1;
    check(pmw_detail::textOutlineInset(style,1)==15,"Hairline attribute enables stroke");
    style.outlineMode=0xffffffffu; style.outlineWidthRaw=8*65536;
    check(pmw_detail::textOutlineInset(style,1)==200,"Explicit 8pt is 200 native units");
    style.outlineRelative=true; style.pointSize=72; style.outlineWidthRaw=786;
    const double baseInset=pmw_detail::textOutlineInset(style,1);
    check(std::abs(baseInset-30.22)<0.1,"Medium relative candidate at 72pt");
    check(std::abs(pmw_detail::textOutlineInset(style,2.4423675537109375)/baseInset-
                   2.4423675537109375)<1e-8,"Relative outline scales linearly with fitted text");
    style.outlineRelative=false;
    style.outlineWidthRaw=8*65536;
    check(pmw_detail::textOutlineInset(style,2.4423675537109375)==200,
          "Explicit point width remains independent of fitted scale");
    QImage image(100,100,QImage::Format_RGB32); image.fill(Qt::white);
    QPainter painter(&image); QPainterPath glyph;
    glyph.setFillRule(Qt::OddEvenFill); glyph.addRect(20,20,60,60); glyph.addRect(40,40,20,20);
    painter.fillPath(glyph,Qt::blue);
    pmw_detail::paintInsetTextOutline(painter,glyph,QPen(Qt::black,4)); painter.end();
    check(image.pixelColor(21,30)==QColor(Qt::black),"Outline inside outer edge");
    check(image.pixelColor(25,30)==QColor(Qt::blue),"Interior beyond inset retained");
    check(image.pixelColor(19,30)==QColor(Qt::white),"No expansion beyond glyph");
    check(image.pixelColor(40,50)==QColor(Qt::white),"Counter stays open");
    check(image.pixelColor(39,50)==QColor(Qt::black),"Outline inside counter edge");
}
void syntheticHeadlineGradient() {
    PmwSceneObject object;
    object.bounds=QRectF(10,20,400,200);
    object.headlineGradientStops={{0.05,QColor(Qt::red)},{0.95,QColor(Qt::blue)}};
    object.headlineGradientAngle=0;
    auto gradient=pmw_detail::headlineRenderGradient(object);
    check(gradient.start()==QPointF(10,120) && gradient.finalStop()==QPointF(410,120),
          "Zero angle headline gradient unchanged");
    object.headlineGradientAngle=std::acos(-1.0)/4.0;
    gradient=pmw_detail::headlineRenderGradient(object);
    const QPointF delta=gradient.finalStop()-gradient.start();
    check(delta.x()>0 && delta.y()>0 && std::abs(delta.x()-delta.y())<1e-8,
          "Positive headline fill angle slopes down-right in local coordinates");
    check(gradient.stops()==object.headlineGradientStops,"Headline fill retains stored stops");
    object.headlineGradientAngle=-std::acos(-1.0)/4.0;
    gradient=pmw_detail::headlineRenderGradient(object);
    check(gradient.finalStop().y()<gradient.start().y(),"Negative fill angle slopes up-right");
    object.headlineGradientAngle=0;
    object.headlineGradientSpanRaw=240;
    gradient=pmw_detail::headlineRenderGradient(object);
    check(gradient.start()==QPointF(60,120) && gradient.finalStop()==QPointF(360,120),
          "Recorded span converted from VIEW units and centered");
    object.headlineGradientSpanRaw=-1;
    gradient=pmw_detail::headlineRenderGradient(object);
    check(gradient.start()==QPointF(10,120) && gradient.finalStop()==QPointF(410,120),
          "Invalid recorded span falls back to box projection");
    object.headlineGradientSpanRaw=1e20;
    gradient=pmw_detail::headlineRenderGradient(object);
    check(gradient.start()==QPointF(10,120) && gradient.finalStop()==QPointF(410,120),
          "Implausible recorded span falls back to box projection");
}
void syntheticComposition() {
    PmwScene scene;
    scene.pageSize = QSizeF(1800,1800);
    scene.paperSizeMm = QSizeF(25.4,25.4);
    PmwSceneObject background;
    background.bounds = QRectF(0,0,1800,1800);
    background.vectorPath.addRect(background.bounds);
    background.vectorBrush = QBrush(Qt::red);
    PmwSceneObject mask;
    mask.bounds = background.bounds;
    mask.vectorPath.setFillRule(Qt::OddEvenFill);
    mask.vectorPath.addRect(mask.bounds);
    mask.vectorPath.addEllipse(QRectF(450,450,900,900));
    mask.vectorBrush = QBrush(Qt::green);
    PmwSceneObject foreground;
    foreground.bounds = QRectF(800,800,200,200);
    foreground.vectorPath.addRect(foreground.bounds);
    foreground.vectorBrush = QBrush(Qt::blue);
    scene.objects = {background, mask, foreground};
    OutputOptions options;
    options.area = OutputArea::Canvas;
    options.dpi = 180;
    const auto img = Output::raster(scene,options);
    check(img.pixelColor(10,10)==QColor(Qt::green),"Compound mask above background");
    check(img.pixelColor(65,90)==QColor(Qt::red),"Hole exposes previous object");
    check(img.pixelColor(90,90)==QColor(Qt::blue),"Later object is foremost");
}
void syntheticCalibration() {
    const auto scene = Output::calibrationScene();
    check(scene.objects.size()==1,"Calibration object count");
    check(scene.objects.first().vectorStroke.style()==Qt::NoPen,"Calibration must have no stroke");
    check(scene.objects.first().bounds.size()==QSizeF(1800,1800),"Calibration native dimensions");
    check(Output::warnings(scene).isEmpty(),"Calibration must have no warnings");
    OutputOptions options;
    options.dpi=300;
    const auto image=Output::raster(scene,options);
    check(image.size()==QSize(2550,3300),"Calibration paper dimensions");
    // Center is integral in this raster: 300 pixels in both directions.
    check(image.pixelColor(1125,1500)==QColor(Qt::black),"Calibration top left");
    check(image.pixelColor(1424,1799)==QColor(Qt::black),"Calibration bottom right");
    check(image.pixelColor(1124,1650)==QColor(Qt::white),"Calibration left exterior");
    check(image.pixelColor(1425,1650)==QColor(Qt::white),"Calibration right exterior");
    check(image.pixelColor(1275,1499)==QColor(Qt::white),"Calibration top exterior");
    check(image.pixelColor(1275,1800)==QColor(Qt::white),"Calibration bottom exterior");
}
void precisionGeometry() {
    const auto scene=Output::compactCalibrationScene();
    const auto page=QPageSize(QSizeF(101.6,152.4),QPageSize::Millimeter,"4 x 6",QPageSize::ExactMatch);
    QPageLayout layout(page,QPageLayout::Portrait,QMarginsF(5,10,5,10),QPageLayout::Millimeter,QMarginsF(4,8,4,8));
    auto plan=planPrint(scene,OutputArea::Canvas,layout,{});
    check(plan.valid(),"Compact target fits photo page");
    check(std::abs(plan.artworkMm.width()-25.4)<1e-7 && std::abs(plan.artworkMm.height()-25.4)<1e-7,"Placement preserves physical size");
    check(std::abs(plan.artworkMm.center().x()-layout.paintRect().center().x())<1e-7,"Centered X");
    check(std::abs(plan.artworkMm.center().y()-layout.paintRect().center().y())<1e-7,"Centered Y");
    plan=planPrint(scene,OutputArea::Canvas,layout,{PrintAnchor::TopLeftPrintable,{}});
    check(plan.valid() && plan.artworkMm.topLeft()==QPointF(5,10),"Printable top-left origin");
    plan=planPrint(scene,OutputArea::Canvas,layout,{PrintAnchor::Custom,{12,20}});
    check(plan.valid(),"Custom offset fits");
    QImage image(1016,1524,QImage::Format_RGB32); image.fill(Qt::white);
    QPainter painter(&image);
    paintPlaced(painter,scene,OutputArea::Canvas,plan,10,10);
    check(painter.end(),"Placement painter finalizes");
    check(image.pixelColor(120,200)==QColor(Qt::black),"Placed square first pixel");
    check(image.pixelColor(373,453)==QColor(Qt::black),"Placed square last pixel");
    check(image.pixelColor(374,330)==QColor(Qt::white),"Placed square exterior X");
    check(image.pixelColor(247,454)==QColor(Qt::white),"Placed square exterior Y");
    const auto half=planPrint(scene,OutputArea::Canvas,layout,{PrintAnchor::Custom,{12,20},0.5});
    check(half.valid()&&std::abs(half.artworkMm.width()-12.7)<1e-8,"Explicit half scale");
    image.fill(Qt::white);QPainter scaled(&image);paintPlaced(scaled,scene,OutputArea::Canvas,half,10,10);scaled.end();
    check(image.pixelColor(120,200)==QColor(Qt::black)&&image.pixelColor(246,326)==QColor(Qt::black)&&image.pixelColor(247,250)==QColor(Qt::white),"Half scale changes actual painted dimensions");
    check(!planPrint(scene,OutputArea::Canvas,layout,{PrintAnchor::Custom,{12,20},0}).valid(),"Reject zero scale");
    check(!planPrint(scene,OutputArea::Canvas,layout,{PrintAnchor::Custom,{0,0}}).valid(),"Margins reject bad offset");
    check(!planPrint(scene,OutputArea::Canvas,layout,{PrintAnchor::Custom,{90,140}}).valid(),"Overflow rejects no auto-fit");
    check(!planPrint(scene,OutputArea::Canvas,layout,{PrintAnchor::Custom,{std::numeric_limits<double>::quiet_NaN(),0}}).valid(),"Reject nonfinite offset");
    check(!planPrint(Output::calibrationScene(),OutputArea::Canvas,layout,{}).valid(),"Large canvas not squeezed to photo page");
    layout.setMode(QPageLayout::FullPageMode);
    layout.setMargins(QMarginsF());
    check(!planPrint(scene,OutputArea::Canvas,layout,{PrintAnchor::Custom,{0,0}}).valid(),"Full-page mode cannot bypass minimum margins");
    QPageLayout landscape(page,QPageLayout::Landscape,QMarginsF(5,10,5,10),QPageLayout::Millimeter);
    check(planPrint(scene,OutputArea::Canvas,landscape,{}).valid(),"Landscape placement");
    QPageLayout letter(QPageSize(QPageSize::Letter),QPageLayout::Portrait,QMarginsF(5,5,5,5),QPageLayout::Millimeter);
    auto full=planPrint(Output::calibrationScene(),OutputArea::Paper,letter,{PrintAnchor::Custom,{0,0}});
    check(full.valid() && full.artworkMm.topLeft()==QPointF(25.4,25.4),"Full paper preserves document margins");
    // Exercise the new print path through Qt's PDF printer, without physical hardware.
    QTemporaryDir temp;
    QPrinter printer(QPrinter::HighResolution);
    printer.setOutputFormat(QPrinter::PdfFormat);
    printer.setOutputFileName(temp.filePath("placed.pdf"));
    printer.setPageLayout(QPageLayout(page,QPageLayout::Portrait,QMarginsF(5,10,5,10),QPageLayout::Millimeter));
    OutputOptions options; options.area=OutputArea::Canvas;
    printPlaced(printer,scene,options,{PrintAnchor::Custom,{12,20}});
    QFile pdf(temp.filePath("placed.pdf"));
    check(pdf.open(QIODevice::ReadOnly) && pdf.read(5)=="%PDF-","Precision PDF print path");
}
void registrationGeometry() {
    const auto scene=Output::registrationScene();
    check(scene.objects.size()==9,"Registration square and eight crosses");
    const auto &a=scene.objects.at(1).bounds;
    const auto &b=scene.objects.at(3).bounds;
    const auto &c=scene.objects.at(6).bounds;
    check(b.center().x()-a.center().x()==6*PmwUnitsPerInch,"Horizontal fiducial span");
    check(c.center().y()-a.center().y()==8*PmwUnitsPerInch,"Vertical fiducial span");
    check(Output::warnings(scene).isEmpty(),"Registration target has no fidelity warnings");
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
// Exercise the real decoder, not just synthetic PmwTextStyle values.
// The fixture chains visit the independent stroke fields before the mode.
void checkRecordedOutline(const QString &path, const PmwScene &scene) {
    const auto name=QFileInfo(path).fileName();
    quint32 mode=0, width=0;
    bool relative=false;
    if (name=="to00_base.sig") {}
    else if (name=="to01_thin.sig") mode=1;
    else if (name=="to02_medium.sig" || name=="to04_arch.sig" || name=="tw04_arch_stretch.sig") {
        mode=0xffffffffu; width=786; relative=true;
    } else if (name=="to03_thick.sig") {
        mode=0xffffffffu; width=8*65536;
    } else if (name=="if cigs r so bad why do they look so cool.sig") {
        int titles=0;
        for (const auto &object : scene.objects) {
            if (!object.text.startsWith("If Cigs") && !object.text.startsWith("Why do they look")) continue;
            const quint32 expected=object.text.startsWith("If Cigs") ? 786 : 491;
            check(!object.textSpans.isEmpty(),"Artist title has decoded text spans");
            for (const auto &span : object.textSpans) {
                const auto &style=span.style;
                check(style.outline && style.outlineMode==0xffffffffu && style.outlineRelative &&
                    style.outlineWidthRaw==expected,"Artist title retains relative stroke fields");
                check(pmw_detail::textOutlineInset(style,object.textScaleY)>0,"Artist title has nonzero outline inset");
            }
            ++titles;
        }
        check(titles==2,"Both artist titles tested");
        return;
    } else return;
    int spans=0;
    for (const auto &object : scene.objects) {
        for (const auto &span : object.textSpans) {
            const auto &style=span.style;
            check(style.outline==(mode!=0) && style.outlineMode==mode &&
                style.outlineRelative==relative && style.outlineWidthRaw==width,
                "Controlled ordinary text outline fields survive decoding");
            check((pmw_detail::textOutlineInset(style,object.textScaleY)>0)==(mode!=0),
                "Controlled outline mode yields expected inset");
            ++spans;
        }
    }
    check(spans>0,"Controlled text specimen has decoded spans");
    if (name=="tw04_arch_stretch.sig") {
        for (const auto &object : scene.objects) {
            if (object.text!=QStringLiteral("HOOH")) continue;
            check(std::abs(object.textScaleY-2.4423675537109375)<1e-8,
                  "Stretched outline control decodes vertical scale");
            for (const auto &span : object.textSpans) {
                check(std::abs(pmw_detail::textOutlineInset(span.style,object.textScaleY)-73.82)<0.2,
                      "Stretched outline control uses calibrated candidate inset");
            }
        }
    }
    // An actual high-enough-resolution render catches a missing black stroke.
    OutputOptions options; options.dpi=150; options.allowApproximate=true;
    const auto image=Output::raster(scene,options);
    int black=0;
    for (int y=0;y<image.height();++y) for (int x=0;x<image.width();++x) {
        const auto c=image.pixelColor(x,y);
        if (c.red()<80 && c.green()<80 && c.blue()<80) ++black;
    }
    check(mode==0 ? black==0 : black>100,"Controlled outline is actually painted");
}
int corpus(const QString &root) {
    QTextStream out(stdout),err(stderr);
    QDirIterator it(root,{"*.sig","*.SIG"},QDir::Files,QDirIterator::Subdirectories);
    int count=0,failed=0;
    while (it.hasNext()) {
        const auto path=it.next(); ++count;
        try {
            const auto scene=PmwSceneReader::read(PmwReader::read(path));
            checkRecordedOutline(path,scene);
            for (const auto &object : scene.objects) {
                if (!object.vectorPath.isEmpty() &&
                    (object.vectorStrokeKind==1 || object.vectorStrokeKind==6)) {
                    check(object.vectorStroke.widthF()==25.0*object.vectorStrokeWidthRaw,
                          "Vector stroke width converted from points");
                }
            }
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
        syntheticWmf();
        syntheticComposition();
        syntheticHeadlineGradient();
        syntheticHeadlineDepth();
        syntheticHeadlineBold();
        syntheticOutlineGeometry();
        syntheticArch();
        syntheticRecordedArch();
        syntheticCalibration();
        precisionGeometry();
        registrationGeometry();
        synthetic();
        return 0;
    } catch (const std::exception &e) { QTextStream(stderr) << e.what() << '\n'; return 1; }
}
