#include <avryj-printshop/output.h>
#include <avryj-printshop/pmwpreviewrenderer.h>
#include <QFontDatabase>
#include <QImageWriter>
#include <QFileInfo>
#include <QPageLayout>
#include <QPageSize>
#include <QPdfWriter>
#include <QSaveFile>
#include <QSvgGenerator>
#include <QSet>
#include <cmath>
#include <stdexcept>

namespace avryj_printshop {
namespace {
void require(bool condition, const char *message)
{
    if (!condition) throw std::runtime_error(message);
}
QSizeF targetSize(const PmwScene &scene, const OutputOptions &options)
{
    return options.targetSizeMm.isValid() ? options.targetSizeMm : Output::sizeMm(scene,options.area);
}
void check(const PmwScene &scene, const OutputOptions &options)
{
    require(options.dpi >= 1 && options.dpi <= 9600, "DPI must be between 1 and 9600");
    const auto source = Output::sizeMm(scene,options.area);
    require(source.isValid() && !source.isEmpty() && std::isfinite(source.width()) && std::isfinite(source.height()), "Invalid source size");
    const auto size = targetSize(scene,options);
    require(size.isValid() && std::isfinite(size.width()) && std::isfinite(size.height()) &&
            size.width() <= 5000 && size.height() <= 5000 && !size.isEmpty(), "Invalid physical output size");
    if (!options.allowApproximate) {
        const auto warnings = Output::warnings(scene);
        if (!warnings.isEmpty()) throw std::runtime_error(warnings.join("; ").toStdString());
    }
}
}
PmwScene Output::calibrationScene()
{
    PmwScene scene;
    scene.paperSizeMm = QSizeF(215.9, 279.4);
    // A generous margin makes the calibration sheet usable on printers
    // with larger hardware margins, without permitting scaling.
    scene.marginsMm = QMarginsF(25.4, 25.4, 25.4, 25.4);
    scene.pageSize = QSizeF(6.5 * PmwUnitsPerInch, 9.0 * PmwUnitsPerInch);
    PmwSceneObject square;
    square.type = PmwObjectType::Graphic;
    const double side = PmwUnitsPerInch;
    square.bounds = QRectF((scene.pageSize.width()-side)/2,
                           (scene.pageSize.height()-side)/2, side, side);
    square.transformedBounds = square.bounds;
    square.vectorPath.addRect(square.bounds);
    square.vectorFill = Qt::black;
    square.vectorBrush = QBrush(Qt::black);
    square.vectorStroke = QPen(Qt::NoPen);
    scene.objects.append(square);
    return scene;
}
PmwScene Output::compactCalibrationScene()
{
    auto scene = calibrationScene();
    scene.paperSizeMm = QSizeF(25.4,25.4);
    scene.marginsMm = QMarginsF();
    scene.pageSize = QSizeF(PmwUnitsPerInch,PmwUnitsPerInch);
    auto &square = scene.objects.first();
    square.bounds = QRectF(QPointF(),scene.pageSize);
    square.transformedBounds = square.bounds;
    square.vectorPath = QPainterPath();
    square.vectorPath.addRect(square.bounds);
    return scene;
}
PmwScene Output::registrationScene()
{
    auto scene = calibrationScene();
    // 3 x 3 crosshairs spaced 3 in horizontally and 4 in vertically.
    // Their center-to-center extent is 6 x 8 in, with the original one-inch
    // square in the middle (omit the center cross to keep square edges clean).
    const double u = PmwUnitsPerInch;
    const QPointF center(scene.pageSize.width()/2,scene.pageSize.height()/2);
    for (int y=-1; y<=1; ++y) for (int x=-1; x<=1; ++x) {
        if (x==0 && y==0) continue;
        const QPointF c = center + QPointF(x*3*u,y*4*u);
        PmwSceneObject mark;
        mark.type = PmwObjectType::Graphic;
        mark.bounds = QRectF(c-QPointF(u/16,u/16),QSizeF(u/8,u/8));
        mark.transformedBounds = mark.bounds;
        mark.vectorPath.setFillRule(Qt::WindingFill);
        mark.vectorPath.addRect(QRectF(c.x()-u/16,c.y()-u/200,u/8,u/100));
        mark.vectorPath.addRect(QRectF(c.x()-u/200,c.y()-u/16,u/100,u/8));
        mark.vectorFill = Qt::black;
        mark.vectorBrush = QBrush(Qt::black);
        mark.vectorStroke = QPen(Qt::NoPen);
        scene.objects.append(mark);
    }
    return scene;
}
QSizeF Output::sizeMm(const PmwScene &scene, OutputArea area)
{
    return area == OutputArea::Paper ? scene.paperSizeMm : scene.canvasSizeMm();
}
QSize Output::rasterSize(const PmwScene &scene, const OutputOptions &options)
{
    const auto size = targetSize(scene,options);
    require(options.dpi >= 1 && options.dpi <= 9600, "Invalid DPI");
    const double w = std::round(size.width() * options.dpi / 25.4);
    const double h = std::round(size.height() * options.dpi / 25.4);
    require(std::isfinite(w) && std::isfinite(h) && w >= 1 && h >= 1 &&
            w <= 100000 && h <= 100000 && w*h <= 128.0*1024*1024,
            "Raster output exceeds 512 MiB allocation limit");
    return QSize(int(w), int(h));
}
QStringList Output::warnings(const PmwScene &scene)
{
    QStringList result = scene.warnings;
    QSet<QString> fonts;
    bool hasText = false;
    for (const auto &object : scene.objects) {
        hasText = hasText || !object.textSpans.isEmpty();
        for (const auto &span : object.textSpans)
            if (!span.style.fontFamily.isEmpty()) fonts.insert(span.style.fontFamily);
        if (!object.headlineFont.isEmpty()) fonts.insert(object.headlineFont);
        if (!object.vectorAppearanceSupported)
            result << QString("Unsupported graphic appearance (record %1)").arg(object.recordId);
    }
    if (hasText) result << "Text shaping and glyph advances have not been reference-render validated";
    const auto available = QFontDatabase::families();
    for (const auto &font : fonts) {
        if (!available.contains(font, Qt::CaseInsensitive)) result << "Missing font: " + font;
        if (font.contains("Webdings", Qt::CaseInsensitive) || font.contains("Wingdings", Qt::CaseInsensitive) ||
            font.contains("Symbols", Qt::CaseInsensitive)) result << "Legacy symbol mapping unverified: " + font;
    }
    for (const auto type : scene.unhandledTypes)
        result << QString("Unsupported scene type 0x%1").arg(type, 0, 16);
    result.removeDuplicates();
    result.sort();
    return result;
}
void Output::paint(QPainter &p, const PmwScene &scene, OutputArea area,
                   double sx, double sy, bool showBounds)
{
    require(p.isActive() && std::isfinite(sx) && std::isfinite(sy) && sx > 0 && sy > 0,
            "Invalid output painter or scale");
    p.save();
    p.scale(sx, sy);
    const QRectF physicalPage(QPointF(), sizeMm(scene, area));
    p.setClipRect(physicalPage, Qt::IntersectClip);
    p.fillRect(physicalPage, Qt::white);
    if (area == OutputArea::Paper) p.translate(scene.marginsMm.left(), scene.marginsMm.top());
    p.scale(PmwMmPerUnit, PmwMmPerUnit);
    PmwPreviewRenderer::paint(p, scene, showBounds);
    p.restore();
}
QImage Output::raster(const PmwScene &scene, const OutputOptions &options)
{
    check(scene, options);
    QImage image(rasterSize(scene, options), QImage::Format_RGB32);
    require(!image.isNull(), "Cannot allocate output image");
    image.fill(Qt::white);
    image.setDotsPerMeterX(qRound(options.dpi / 0.0254));
    image.setDotsPerMeterY(qRound(options.dpi / 0.0254));
    QPainter p(&image);
    const auto source=sizeMm(scene,options.area);
    const auto target=targetSize(scene,options);
    paint(p, scene, options.area, options.dpi / 25.4 * (target.width()/source.width()), options.dpi / 25.4 * (target.height()/source.height()));
    require(p.end(), "Cannot finalize raster painter");
    return image;
}
void Output::save(const QString &path, const PmwScene &scene, const OutputOptions &options)
{
    check(scene, options);
    const QString ext = QFileInfo(path).suffix().toLower();
    require(ext == "png" || ext == "pdf" || ext == "svg", "Expected .png, .pdf or .svg extension");
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) throw std::runtime_error(file.errorString().toStdString());
    if (ext == "png") {
        QImageWriter writer(&file, "png");
        if (!writer.write(raster(scene, options))) throw std::runtime_error(writer.errorString().toStdString());
    } else if (ext == "pdf") {
        QPdfWriter writer(&file);
        writer.setResolution(options.dpi);
        const auto target=targetSize(scene,options);
        const auto source=sizeMm(scene,options.area);
        auto mm = target;
        const auto orientation = mm.width() > mm.height() ? QPageLayout::Landscape : QPageLayout::Portrait;
        if (orientation == QPageLayout::Landscape) mm.transpose();
        const auto size = QPageSize(mm, QPageSize::Millimeter, "avryj-printshop", QPageSize::ExactMatch);
        require(writer.setPageLayout(QPageLayout(size, orientation, QMarginsF(), QPageLayout::Millimeter)),
                "Cannot set PDF page layout");
        QPainter p(&writer);
        paint(p, scene, options.area, options.dpi / 25.4 * (target.width()/source.width()), options.dpi / 25.4 * (target.height()/source.height()));
        require(p.end(), "Cannot finalize PDF painter");
    } else {
        QSvgGenerator writer;
        writer.setOutputDevice(&file);
        // Use 254 DPI: ten logical pixels per mm, integral for letter/A4.
        constexpr int svgDpi = 254;
        const auto mm = targetSize(scene,options);
        const auto source=sizeMm(scene,options.area);
        writer.setResolution(svgDpi);
        writer.setSize(QSize(qRound(mm.width()*10), qRound(mm.height()*10)));
        writer.setViewBox(QRectF(0, 0, mm.width()*10, mm.height()*10));
        QPainter p(&writer);
        paint(p, scene, options.area, 10*(mm.width()/source.width()), 10*(mm.height()/source.height()));
        require(p.end(), "Cannot finalize SVG painter");
    }
    if (!file.commit()) throw std::runtime_error(file.errorString().toStdString());
}
}
