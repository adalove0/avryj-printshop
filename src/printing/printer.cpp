#include <avryj-printshop/output.h>
#include <QPrinter>
#include <QPainter>
#include <QPageLayout>
#include <cmath>
#include <stdexcept>

namespace avryj_printshop {
void Output::print(QPrinter &printer, const PmwScene &scene, const OutputOptions &options)
{
    if (!options.allowApproximate) {
        const auto issues = warnings(scene);
        if (!issues.isEmpty()) throw std::runtime_error(issues.join("; ").toStdString());
    }
    const auto target = sizeMm(scene, options.area);
    if (target.isEmpty() || !std::isfinite(target.width()) || !std::isfinite(target.height()))
        throw std::runtime_error("Invalid print size");
    // Do not override the user's printer selection or paper after the dialog.
    const auto layout = printer.pageLayout();
    const auto physical = layout.fullRect(QPageLayout::Millimeter).size();
    if (std::abs(physical.width()-target.width()) > 0.5 ||
        std::abs(physical.height()-target.height()) > 0.5)
        throw std::runtime_error("Selected paper does not match output dimensions; no automatic scaling");
    const auto printable = layout.paintRect(QPageLayout::Millimeter);
    const QRectF content = options.area == OutputArea::Paper
        ? QRectF(QPointF(scene.marginsMm.left(), scene.marginsMm.top()), scene.canvasSizeMm())
        : QRectF(QPointF(), target);
    if (!printable.adjusted(-0.1,-0.1,0.1,0.1).contains(content))
        throw std::runtime_error("Artwork canvas exceeds printer's printable area; no automatic scaling");
    printer.setFullPage(true);
    QPainter p(&printer);
    if (!p.isActive()) throw std::runtime_error("Cannot start print job");
    paint(p, scene, options.area, printer.logicalDpiX()/25.4, printer.logicalDpiY()/25.4);
    if (!p.end()) throw std::runtime_error("Cannot finalize print job");
    if(printer.printerState()==QPrinter::Error||printer.printerState()==QPrinter::Aborted)
        throw std::runtime_error("Print engine reported an error or abort; inspect the operating system print queue before retrying");
}
}
