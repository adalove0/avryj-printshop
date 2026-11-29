#include <avryj-printshop/printlayout.h>
#include <QPainter>
#include <QPrinter>
#include <QPrinterInfo>
#include <QStringList>
#include <QtGlobal>
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace avryj_printshop {
namespace {
bool finiteRect(const QRectF &r)
{
    return std::isfinite(r.x()) && std::isfinite(r.y()) &&
           std::isfinite(r.width()) && std::isfinite(r.height()) && !r.isEmpty();
}
QString dimensions(const QSizeF &s)
{
    if(!s.isValid()||s.isEmpty())return "not reported";
    return QString("%1 x %2 mm (%3 x %4 in)")
        .arg(s.width(),0,'f',2).arg(s.height(),0,'f',2)
        .arg(s.width()/25.4,0,'f',3).arg(s.height()/25.4,0,'f',3);
}
QString rectangle(const QRectF &r)
{
    return QString("x=%1, y=%2; ").arg(r.x(),0,'f',2).arg(r.y(),0,'f',2) + dimensions(r.size());
}
}
PrintPlan planPrint(const PmwScene &scene, OutputArea area, const QPageLayout &layout,
                    const PrintPlacement &placement)
{
    PrintPlan result;
    auto mmLayout = layout;
    mmLayout.setUnits(QPageLayout::Millimeter);
    result.pageMm = mmLayout.fullRect();
    // FullPageMode ignores margins, so construct the safe area explicitly.
    const auto m = mmLayout.margins(), minimum = mmLayout.minimumMargins();
    result.printableMm = result.pageMm.marginsRemoved(QMarginsF(
        std::max(m.left(),minimum.left()), std::max(m.top(),minimum.top()),
        std::max(m.right(),minimum.right()), std::max(m.bottom(),minimum.bottom())));
    result.printableMm = result.printableMm.intersected(result.pageMm);
    if (!std::isfinite(placement.scale) || placement.scale <= 0 || placement.scale > 100) {
        result.error = "Invalid application scale."; return result;
    }
    const QRectF source(QPointF(), Output::sizeMm(scene,area)*placement.scale);
    const QRectF canvas((area == OutputArea::Paper ? QPointF(scene.marginsMm.left(),scene.marginsMm.top()) : QPointF())*placement.scale,
                        scene.canvasSizeMm()*placement.scale);
    if (!layout.isValid() || !finiteRect(result.pageMm) || !finiteRect(result.printableMm) ||
        !finiteRect(source) || !finiteRect(canvas)) {
        result.error = "Invalid page, artwork or printable dimensions.";
        return result;
    }
    // Preserve blank paper margins when selected, and center the actual canvas in the printable area.
    QPointF origin;
    switch (placement.anchor) {
    case PrintAnchor::CenterPrintable:
        origin = result.printableMm.center() - canvas.center(); break;
    case PrintAnchor::TopLeftPrintable:
        origin = result.printableMm.topLeft() - canvas.topLeft(); break;
    case PrintAnchor::Custom:
        origin = placement.offsetMm; break;
    }
    result.sourceMm = source.translated(origin);
    result.artworkMm = canvas.translated(origin);
    // Tiny floating-point allowance only; not a physical clipping allowance.
    constexpr double eps = 1e-7;
    if (!finiteRect(result.sourceMm) || !finiteRect(result.artworkMm))
        result.error = "Invalid placement offset.";
    else if (!source.adjusted(-eps,-eps,eps,eps).contains(canvas))
        result.error = "The source canvas extends beyond its document paper. Select Artwork canvas instead.";
    else if (!result.pageMm.adjusted(-eps,-eps,eps,eps).contains(result.sourceMm))
        result.error = "The selected source extends beyond the driver page. Reduce the explicit scale, select Artwork canvas or choose a larger supported paper size.";
    else if (!result.printableMm.adjusted(-eps,-eps,eps,eps).contains(result.artworkMm))
        result.error = "The artwork canvas does not fit inside the printable area at this placement. Reduce the explicit scale or choose a different placement. No automatic scaling or clipping will be applied.";
    return result;
}

void paintPlaced(QPainter &p, const PmwScene &scene, OutputArea area,
                 const PrintPlan &plan, double sx, double sy)
{
    if (!plan.valid() || !std::isfinite(sx) || !std::isfinite(sy) || sx<=0 || sy<=0)
        throw std::runtime_error("Invalid precision print plan or scale");
    p.save();
    p.setClipRect(QRectF(plan.printableMm.x()*sx,plan.printableMm.y()*sy,
                         plan.printableMm.width()*sx,plan.printableMm.height()*sy), Qt::IntersectClip);
    p.translate(plan.sourceMm.x()*sx,plan.sourceMm.y()*sy);
    const auto original=Output::sizeMm(scene,area);
    Output::paint(p,scene,area,sx*plan.sourceMm.width()/original.width(),sy*plan.sourceMm.height()/original.height());
    p.restore();
}

void printPlaced(QPrinter &printer, const PmwScene &scene, const OutputOptions &options,
                 const PrintPlacement &placement)
{
    if (!options.allowApproximate) {
        const auto issues = Output::warnings(scene);
        if (!issues.isEmpty()) throw std::runtime_error(issues.join("; ").toStdString());
    }
    const auto plan = planPrint(scene,options.area,printer.pageLayout(),placement);
    if (!plan.valid()) throw std::runtime_error(plan.error.toStdString());
    printer.setFullPage(true);
    QPainter painter(&printer);
    if (!painter.isActive()) throw std::runtime_error("Cannot start print job");
    // Do not change paper size, orientation, media or resolution after the driver dialog.
    paintPlaced(painter,scene,options.area,plan,printer.logicalDpiX()/25.4,printer.logicalDpiY()/25.4);
    if (!painter.end()) throw std::runtime_error("Cannot finalize print job");
    if(printer.printerState()==QPrinter::Error||printer.printerState()==QPrinter::Aborted)
        throw std::runtime_error("Print engine reported an error or abort; inspect the operating system print queue before retrying");
}

QString printerDiagnostics(const QPrinter &printer)
{
    const QPrinterInfo info(printer);
    auto layout = printer.pageLayout();
    layout.setUnits(QPageLayout::Millimeter);
    layout.setMode(QPageLayout::StandardMode);
    const auto min = layout.minimumMargins();
    QStringList lines;
    lines << "Avryj Printshop printer diagnostics (Qt-reported; not a hardware measurement)"
          << "Printer: " + printer.printerName()
          << "Output destination: " + (printer.outputFormat()==QPrinter::PdfFormat ? QString("PDF file: ")+printer.outputFileName() : QString("native print system"))
          << "Qt discovered printers: " + QPrinterInfo::availablePrinterNames().join(", ")
          << "Qt default printer: " + QPrinterInfo::defaultPrinterName()
          << "Description: " + info.description()
          << "Model: " + info.makeAndModel()
          << "Driver-selected page: " + layout.pageSize().name() + " / " + dimensions(layout.fullRect().size())
          << "Printable rectangle: " + rectangle(layout.paintRect())
          << QString("Minimum margins L/T/R/B: %1 / %2 / %3 / %4 mm").arg(min.left()).arg(min.top()).arg(min.right()).arg(min.bottom())
          << QString("Logical DPI: %1 x %2; selected resolution: %3").arg(printer.logicalDpiX()).arg(printer.logicalDpiY()).arg(printer.resolution())
          << QString("Custom page sizes reported: %1").arg(info.supportsCustomPageSizes() ? "yes" : "no or unknown")
          << "Minimum reported size: " + dimensions(info.minimumPhysicalPageSize().size(QPageSize::Millimeter))
          << "Maximum reported size: " + dimensions(info.maximumPhysicalPageSize().size(QPageSize::Millimeter))
          << "Reported paper sizes (not necessarily supported with the selected media type):";
    for (const auto &size : info.supportedPageSizes())
        lines << "  " + size.name() + ": " + dimensions(size.size(QPageSize::Millimeter));
    QStringList resolutions;
    for (int dpi : info.supportedResolutions()) resolutions << QString::number(dpi);
    lines << "Reported resolutions: " + resolutions.join(", ")
          << "Media type, driver scaling, driver version and accepted media/size combinations are not exposed by this Qt report."
          << "Record these separately from the manufacturer's driver dialog.";
#ifdef Q_OS_LINUX
    lines << "CUPS_SERVER override: " + qEnvironmentVariable("CUPS_SERVER", "(not set)")
          << "Check lpstat -e and lpstat -t in the same environment as Avryj Printshop. Qt discovery is not proof of a persistent CUPS queue or physical printing.";
#endif
    return lines.join('\n');
}
}
