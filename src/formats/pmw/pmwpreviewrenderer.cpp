#include <printworks/pmwpreviewrenderer.h>

#include <QPainterPath>
#include <QFont>
#include <QPen>

#include <algorithm>

namespace {

using namespace printworks;

void paintText(
    QPainter &painter,
    const PmwSceneObject &object,
    const QSizeF &pageSize)
{
    if (object.text.isEmpty())
        return;

    QFont font;

    painter.setPen(Qt::black);

    // For single characters, fit the glyph into
    // the object bounds as a diagnostic preview.

    if (object.text.size() == 1)
    {
        font.setPixelSize(1000);

        QPainterPath path;

        path.addText(
            QPointF(0, 0),
            font,
            object.text
        );

        const QRectF glyphBounds =
            path.boundingRect();

        if (glyphBounds.isEmpty())
            return;

        const double scale = 0.8 * std::min(
            object.bounds.width()
                / glyphBounds.width(),
            object.bounds.height()
                / glyphBounds.height()
        );

        painter.save();

        painter.translate(
            object.bounds.center());

        painter.scale(scale, scale);

        painter.translate(
            -glyphBounds.center());

        painter.fillPath(path, Qt::black);

        painter.restore();

        return;
    }

    // Temporary typography for longer text.
    // Replace this with decoded PMW formatting
    // and layout information later.

    font.setPixelSize(
        std::max(
            1,
            qRound(pageSize.width() / 36.0)
        )
    );

    painter.setFont(font);

    painter.drawText(
        object.bounds,
        Qt::AlignCenter | Qt::TextWordWrap,
        object.text
    );
}

void paintGraphicPlaceholder(
    QPainter &painter,
    const PmwSceneObject &object)
{
    QPen pen(QColor(110, 110, 110));

    pen.setCosmetic(true);

    painter.setPen(pen);
    painter.setBrush(QColor(225, 225, 225));

    painter.drawRect(object.bounds);

    painter.drawLine(
        object.bounds.topLeft(),
        object.bounds.bottomRight()
    );

    painter.drawLine(
        object.bounds.topRight(),
        object.bounds.bottomLeft()
    );
}

void paintGraphic(
    QPainter &painter,
    const PmwSceneObject &object)
{
    if (object.image.isNull())
    {
        paintGraphicPlaceholder(
            painter,
            object
        );

        return;
    }

    painter.setRenderHint(
        QPainter::SmoothPixmapTransform,
        true
    );

    painter.drawImage(
        object.bounds,
        object.image
    );
}

void paintBounds(
    QPainter &painter,
    const QRectF &bounds,
    const QColor &color)
{
    QPen pen(color);

    pen.setCosmetic(true);
    pen.setStyle(Qt::DashLine);

    painter.setPen(pen);
    painter.setBrush(Qt::NoBrush);

    painter.drawRect(bounds);
}

}

namespace printworks {

void PmwPreviewRenderer::paint(
    QPainter &painter,
    const PmwScene &scene,
    bool showBounds)
{
    painter.save();

    painter.setRenderHint(
        QPainter::Antialiasing, true);

    painter.setRenderHint(
        QPainter::TextAntialiasing, true);

    const QRectF page(
        QPointF(0, 0),
        scene.pageSize
    );

    painter.fillRect(page, Qt::white);

    painter.setClipRect(
        page,
        Qt::IntersectClip
    );

    for (const auto &object : scene.objects)
    {
        if (!object.bounds.isValid())
            continue;

        painter.save();

        // Rotate around the original bounds'
        // center, not the transformed bounds.

        const auto center =
            object.bounds.center();

        painter.translate(center);

        painter.rotate(
            object.rotationDegrees());

        painter.translate(-center);

        switch (object.type)
        {
            case PmwObjectType::Text:
                paintText(
                    painter,
                    object,
                    scene.pageSize
                );
                break;

            case PmwObjectType::Graphic:
                paintGraphic(painter, object);
                break;
        }

        if (showBounds)
        {
            paintBounds(
                painter,
                object.bounds,
                QColor(50, 120, 200)
            );
        }

        painter.restore();

        // Transformed bounds are already in page
        // coordinates, so draw them after restoring.

        if (showBounds &&
            object.rotationRadians != 0.0)
        {
            paintBounds(
                painter,
                object.transformedBounds,
                QColor(30, 155, 100)
            );
        }
    }

    painter.restore();
}

}
