#pragma once

#include <avryj-printshop/output.h>
#include <QPageLayout>

namespace avryj_printshop {

// Placement is in physical millimeters from the selected driver's page origin.
// The source may be explicitly scaled; the driver paper is never resized.
enum class PrintAnchor { CenterPrintable, TopLeftPrintable, Custom };
struct PrintPlacement {
    PrintAnchor anchor = PrintAnchor::CenterPrintable;
    QPointF offsetMm;
    double scale = 1.0; // Uniform, explicit application scale; never auto-fit.
};
struct PrintPlan {
    QRectF pageMm;
    QRectF printableMm;
    QRectF sourceMm;  // Full source paper or canvas at its destination.
    QRectF artworkMm; // Actual canvas at its destination, including blank areas.
    QString error;
    bool valid() const { return error.isEmpty(); }
};

PrintPlan planPrint(const PmwScene &, OutputArea, const QPageLayout &, const PrintPlacement &);
// Painter must have its origin at the physical paper origin; scales are device pixels/mm.
void paintPlaced(QPainter &, const PmwScene &, OutputArea, const PrintPlan &, double sx, double sy);
// Same approval requirements as ordinary print; does not change driver paper size.
void printPlaced(QPrinter &, const PmwScene &, const OutputOptions &, const PrintPlacement &);
// Qt-reported settings and capabilities, not a raw driver DEVMODE or proof of media compatibility.
QString printerDiagnostics(const QPrinter &);

}
