#include "pmwrender_p.h"
#include <QPen>

namespace {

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
    using namespace pmw_detail;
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

    // The overlap specimens serialize the foremost object first.
    for (auto it = scene.objects.crbegin(); it != scene.objects.crend(); ++it)
    {
        const auto &object = *it;
        if (!object.bounds.isValid() && object.type != PmwObjectType::Line)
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

            case PmwObjectType::Line:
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
