#pragma once

#include <avryj-printshop/pmwscenereader.h>
#include <QStringList>

class QPrinter;
class QPainter;

namespace avryj_printshop {

enum class OutputArea { Paper, Canvas };
struct OutputOptions
{
    OutputArea area = OutputArea::Paper;
    int dpi = 300;
    bool allowApproximate = false;
    QSizeF targetSizeMm; // Export only; empty uses original dimensions.
};

// All dimensions are physical millimeters; no implicit fit-to-page.
class Output
{
public:
    static PmwScene calibrationScene(); // Stroke-free one-inch square on US Letter.
    static PmwScene compactCalibrationScene(); // One-inch canvas for precision placement.
    static PmwScene registrationScene(); // Letter, 6 x 8 in between outer fiducials.
    static QSizeF sizeMm(const PmwScene &, OutputArea);
    static QSize rasterSize(const PmwScene &, const OutputOptions &);
    static QStringList warnings(const PmwScene &);
    static void paint(QPainter &, const PmwScene &, OutputArea,
                      double pixelsPerMmX, double pixelsPerMmY,
                      bool showBounds = false);
    static QImage raster(const PmwScene &, const OutputOptions & = {});
    static void save(const QString &path, const PmwScene &,
                     const OutputOptions & = {});
    static void print(QPrinter &, const PmwScene &,
                      const OutputOptions & = {});
};

}
