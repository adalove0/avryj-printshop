#pragma once

#include <avryj-printshop/pmwreader.h>
#include <QImage>
#include <QMarginsF>
#include <QPainterPath>
#include <QPen>
#include <QRectF>
#include <QSizeF>
#include <QColor>
#include <QBrush>
#include <QStringList>

namespace avryj_printshop {

enum class PmwObjectType : quint16
{
    Line = 0x000b,
    Text = 0x000e,
    Graphic = 0x0016
};

struct PmwTextFragment
{
    qsizetype textOffset = 0;
    quint32 characterCount = 0;
    quint32 kind = 0;

    qint32 x = 0;
    qint32 advance = 0;

    qint32 metric1 = 0;
    qint32 metric2 = 0;
    qint32 metric3 = 0;
    qint32 metric4 = 0;
};

struct PmwTextLine
{
    qsizetype textOffset = 0;
    quint32 characterCount = 0;

    qint32 baseline = 0;
    qint32 metric1 = 0;
    qint32 metric2 = 0;

    qint32 left = 0;
    qint32 width = 0;

    QList<PmwTextFragment> fragments;
};

enum class PmwAttribute : quint16
{
    FontFamily       = 0x0000,
    FontSize         = 0x0002,

    Bold             = 0x0008,
    Italic           = 0x0009,
    Underline        = 0x000a,

    TextColor        = 0x000f,
    TextOutlineMode = 0x0010, // 1 hairline, all-ones width-bearing
    TextOutlineRelative = 0x0011, // observed named presets
    TextOutlineWidth = 0x0012, // 16.16 points or relative quantity

    Alignment        = 0x1000,
    LineSpacing      = 0x1002,
    ParagraphSpaceAfter = 0x1007
};

struct PmwFormatEntry
{
    quint32 index = 0;

    quint32 spanLength = 0;
    quint32 nextIndex = 0;

    quint16 attribute = 0;
    quint16 unknown = 0;

    quint32 value = 0;
    quint32 auxiliaryValue = 0;
};

struct PmwTextStyle
{
    QString fontFamily;

    double pointSize = 36.0;

    QColor color = Qt::black;

    bool bold = false;
    bool italic = false;
    bool underline = false;
    bool outline = false;
    QColor outlineColor = Qt::black;
    quint32 outlineMode = 0;
    bool outlineRelative = false;
    quint32 outlineWidthRaw = 0;
};

struct PmwTextSpan
{
    qsizetype textOffset = 0;
    qsizetype characterCount = 0;

    PmwTextStyle style;
};

struct PmwTextParagraph
{
    qsizetype textOffset = 0;
    quint32 characterCount = 0;

    quint32 styleId = 0;
    quint32 defaultFontId = 0;

    quint32 initialSpanLength = 0;
    quint32 initialFormattingRoot = 0;
    quint32 localFormattingRoot = 0;

    QList<PmwFormatEntry> initialFormatting;
    QList<PmwFormatEntry> localFormatting;

    QByteArray rawData;
};

struct PmwMetafilePrimitive
{
    QPainterPath path;
    QBrush brush;
    QPen pen;
};

struct PmwSceneObject
{
    PmwObjectType type = PmwObjectType::Graphic;

    quint32 recordId = 0;
    qsizetype sceneOffset = 0;

    QRectF bounds;
    QRectF transformedBounds;

    double rotationRadians = 0.0;

    quint32 textResourceId = 0;
    quint32 textArrayId = 0;
    quint32 formattingArrayId = 0;

    QString text;
    QList<PmwTextParagraph> paragraphs;
    QList<PmwTextLine> lines;
    QList<PmwTextSpan> textSpans;

    QByteArray formattingData;
    double textScaleY = 1.0; // candidate resource-level font scale
    quint32 textWarpId = 0;
    QString textWarpName;
    QByteArray textWarpData;

    // Embedded raster image, if present.
    quint32 imageMetadataId = 0;
    quint32 imageDataId = 0;

    QImage image;
    QByteArray embeddedImageData;
    QList<PmwMetafilePrimitive> metafilePrimitives;
    bool isMetafile = false;
    QString graphicDecodeWarning;
    bool imageMirrorX = false;
    bool imageMirrorY = false;
    QString headlineText;
    QString headlineFont;
    QColor headlineColor = Qt::black;
    QGradientStops headlineGradientStops;
    quint16 headlineWarpKind = 0;
    quint16 headlineWarpPreset = 0;
    bool headlineWarpEnabled = true;
    quint16 headlineWeightRaw = 0;
    quint16 headlineSlantRaw = 0;
    quint16 headlineStrokeKind = 0;
    quint16 headlineStrokeWidthRaw = 0;
    QColor headlineStrokeColor;
    double headlineGradientAngle = 0.0; // radians, local Y-down
    double headlineGradientSpanRaw = 0.0; // candidate extent in VIEW units
    QGradientStops headlineEffectStops;
    QColor headlineEffectColor;
    quint16 headlineEffectKind = 0;
    quint16 headlineEffectMode = 0;
    qint16 headlineEffectXRaw = 0;
    qint16 headlineEffectYRaw = 0;
    double headlineEffectScalar = 0.0; // candidate depth magnitude from Head
    qsizetype groupDepth = 0;

    // Decoded vector graphic.
    QPainterPath vectorPath;
    QColor vectorFill;
    QBrush vectorBrush{Qt::NoBrush};
    QPen vectorStroke{Qt::NoPen};

    quint32 vectorFillKind = 0;
    quint16 vectorStrokeKind = 0;
    quint16 vectorStrokeWidthRaw = 0;

    bool vectorAppearanceSupported = true;

    QByteArray rawData;
    
    double rotationDegrees() const;
};

inline constexpr double PmwUnitsPerInch = 1800.0;
inline constexpr double PmwMmPerUnit =
    25.4 / PmwUnitsPerInch;

struct PmwScene
{
    // Usable artwork canvas in native units.
    QSizeF pageSize;

    // Physical paper geometry.
    QSizeF paperSizeMm;
    QMarginsF marginsMm;

    bool landscape = false;

    QSizeF canvasSizeMm() const
    {
        return pageSize * PmwMmPerUnit;
    }

    QList<PmwSceneObject> objects;
    QList<quint16> unhandledTypes;
    QStringList warnings;

    QByteArray trailingData;
};

class PmwSceneReader
{
public:
    static PmwScene read(
        const PmwDocument &document);
};

}
