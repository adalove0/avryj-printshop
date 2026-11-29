#pragma once
#include <avryj-printshop/output.h>
#include <QColorSpace>

namespace avryj_printshop {
// Transitional adapter: preserve the original raster independently of the PMW
// painting scene. The latter is used only for shared preview/print geometry.
struct Artwork {
    QString path, format, explanation;
    PmwScene scene;
    QImage pixels;
    bool sizeFromMetadata = false;
    bool isRaster() const { return !pixels.isNull(); }
    void setPhysicalSize(QSizeF mm);
    static Artwork load(const QString &path);
    static QString openFilter();
    static QStringList exportFormats();
    QStringList conversionNotes(const QString &format) const;
};
struct ArtworkExport {
    OutputArea area = OutputArea::Paper;
    QSizeF sizeMm;
    int dpi = 300;
    bool keepPixels = false;
    bool smooth = true;
    int jpegQuality = 95;
    QColorSpace assignSource; // Explicit assignment; does not transform samples.
    QColorSpace convertTo; // Optional raster-to-raster color transform.
    bool allowApproximate = false;
};
// Hard memory ceiling independent of the UI's overridable warning threshold.
QSize exportPixelSize(const Artwork &, const ArtworkExport &);
void exportArtwork(const QString &path, const Artwork &, const ArtworkExport &);
}
