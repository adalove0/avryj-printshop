#pragma once
#include <QImage>
#include <QJsonObject>
#include <QList>
#include <QSizeF>
#include <QStringList>
#include <QRectF>
class QPrinter;
namespace avryj_printshop {
// Independent of the legacy document decoder. Width/height describe the complete
// test sheet including labels, not a printable driver page.
struct PitchSettings {
    double start=50.25, end=50.35;
    int candidates=11;
    QSizeF sizeMm{180,120};
    int dpiX=600,dpiY=600;
    bool mechanical=false,color=false,horizontal=false;
};
struct PitchTarget { QImage image; QSizeF sizeMm; QList<double> pitches; int patternPixels=0; int identicalAdjacentBands=0; };
QList<double> pitchCandidates(const PitchSettings &);
PitchTarget generatePitchTarget(const PitchSettings &);
// Uses centered actual-size placement. No fit, no clipping, no app-side smooth resampling.
QRectF pitchPlacement(const QSizeF &,const QRectF &printable);
void printPitchTarget(QPrinter &,const PitchTarget &);
QJsonObject pitchSettingsJson(const PitchSettings &);
PitchSettings pitchSettingsFromJson(const QJsonObject &);
struct LentigramInfo {
    QJsonObject optical,mechanical,print;
    QStringList assets;
    QString report;
};
LentigramInfo inspectLentigram(const QString &path);
PitchSettings settingsFromLentigram(const LentigramInfo &,bool mechanical);
}
