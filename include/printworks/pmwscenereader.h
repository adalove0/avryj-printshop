#pragma once

#include <printworks/pmwreader.h>
#include <QImage>
#include <QRectF>
#include <QSizeF>

namespace printworks {

enum class PmwObjectType : quint16
{
    Text = 0x000e,
    Graphic = 0x0016
};

struct PmwSceneObject
{
    PmwObjectType type;

    quint32 recordId = 0;
    qsizetype sceneOffset = 0;

    QRectF bounds;
    QRectF transformedBounds;

    double rotationRadians = 0.0;

    quint32 textResourceId = 0;
    quint32 textArrayId = 0;
    quint32 formattingArrayId = 0;

    QString text;

    // Embedded raster image, if present.
    quint32 imageMetadataId = 0;
    quint32 imageDataId = 0;

    QImage image;

    QByteArray rawData;
    
    double rotationDegrees() const;
};

struct PmwScene
{
    QSizeF pageSize;

    QList<PmwSceneObject> objects;

    QList<quint16> unhandledTypes;

    QByteArray trailingData;
};

class PmwSceneReader
{
public:
    static PmwScene read(
        const PmwDocument &document);
};

}
