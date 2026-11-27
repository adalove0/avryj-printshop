#include "pmwrender_p.h"
#include <QFont>
#include <QPainterPath>
#include <QPen>
#include <QTransform>
#include <QLinearGradient>
#include <cmath>

namespace printworks::pmw_detail {

static void paintGraphicPlaceholder(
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
    if (!object.vectorPath.isEmpty())
    {
        if (!object.vectorAppearanceSupported)
        {
            // Show the actual geometry even when
            // its appearance is not yet supported.
            QPen diagnosticPen(Qt::gray);

            diagnosticPen.setCosmetic(true);
            diagnosticPen.setStyle(Qt::DashLine);

            painter.setPen(diagnosticPen);
            painter.setBrush(Qt::NoBrush);

            painter.drawPath(object.vectorPath);

            return;
        }

        painter.setPen(object.vectorStroke);

        painter.setBrush(object.vectorBrush.style() == Qt::NoBrush && object.vectorFill.isValid()
                         ? QBrush(object.vectorFill) : object.vectorBrush);

        painter.drawPath(object.vectorPath);

        return;
    }

    if (!object.metafilePrimitives.isEmpty()) {
        painter.save();
        const auto center = object.bounds.center();
        painter.translate(center);
        painter.scale(object.imageMirrorX ? -1 : 1, object.imageMirrorY ? -1 : 1);
        painter.translate(-center);
        for (const auto &primitive : object.metafilePrimitives) {
            painter.setPen(primitive.pen);
            painter.setBrush(primitive.brush);
            painter.drawPath(primitive.path);
        }
        painter.restore();
        return;
    }

    if (!object.image.isNull())
    {
        painter.setRenderHint(
            QPainter::SmoothPixmapTransform,
            true
        );

        painter.save();
        const auto center = object.bounds.center();
        painter.translate(center);
        painter.scale(object.imageMirrorX ? -1 : 1, object.imageMirrorY ? -1 : 1);
        painter.translate(-center);
        painter.drawImage(object.bounds,object.image);
        painter.restore();

        return;
    }

    if (!object.headlineText.isEmpty()) {
        // Approximation: fit an ordinary shaped glyph outline to the box.
        // Original headline warp and effects remain unresolved.
        QFont font(object.headlineFont);
        font.setPixelSize(1000);
        QPainterPath glyphs;
        glyphs.addText(QPointF(),font,object.headlineText);
        const auto bounds = glyphs.boundingRect();
        if (!bounds.isEmpty()) {
            painter.save();
            QTransform fit;
            fit.translate(object.bounds.left(), object.bounds.top());
            fit.scale(object.bounds.width()/bounds.width(), object.bounds.height()/bounds.height());
            fit.translate(-bounds.left(), -bounds.top());
            glyphs = fit.map(glyphs);
            if (object.headlineGradientStops.isEmpty()) {
                painter.fillPath(glyphs,object.headlineColor);
            } else {
                // Candidate angle is in radians in the source Y-up
                // coordinate system. Use object space, not font space.
                const QPointF direction(std::cos(object.headlineGradientAngle),
                                        -std::sin(object.headlineGradientAngle));
                const auto center = object.bounds.center();
                const double half = (std::abs(direction.x())*object.bounds.width() +
                                     std::abs(direction.y())*object.bounds.height())/2.0;
                QLinearGradient gradient(center-half*direction,
                                         center+half*direction);
                gradient.setStops(object.headlineGradientStops);
                painter.fillPath(glyphs,QBrush(gradient));
            }
            painter.restore();
            return;
        }
    }
    paintGraphicPlaceholder(painter,object);
}

} // namespace printworks::pmw_detail
