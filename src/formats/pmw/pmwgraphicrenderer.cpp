#include "pmwrender_p.h"
#include "pmwwarp_p.h"
#include <QFont>
#include <QPainterPath>
#include <QPen>
#include <QTransform>
#include <QLinearGradient>
#include <cmath>

namespace avryj_printshop::pmw_detail {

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


static QColor sampleStops(const QGradientStops &stops, double t)
{
    if (stops.isEmpty()) return Qt::transparent;
    if (t<=stops.first().first) return stops.first().second;
    for (qsizetype i=1;i<stops.size();++i) {
        const auto &a=stops[i-1]; const auto &b=stops[i];
        if (t>b.first) continue;
        const double u=b.first>a.first?(t-a.first)/(b.first-a.first):1.0;
        return QColor::fromRgbF(a.second.redF()+(b.second.redF()-a.second.redF())*u,
            a.second.greenF()+(b.second.greenF()-a.second.greenF())*u,
            a.second.blueF()+(b.second.blueF()-a.second.blueF())*u);
    }
    return stops.last().second;
}

QFont headlineRenderFont(const PmwSceneObject &object)
{
    QFont font(object.headlineFont);
    // Observed (1,2) on both styled headlines; this interpretation
    // is provisional, based on the reference artwork. Qt may synthesize.
    if (object.headlineWeightRaw == 1) font.setWeight(QFont::DemiBold);
    if (object.headlineSlantRaw == 2) font.setItalic(true);
    font.setPixelSize(1000);
    return font;
}

QLinearGradient headlineRenderGradient(const PmwSceneObject &object)
{
    // Headline fill angle is in local Y-down coordinates, unlike the
    // recorded extrusion angle. Artist JPEG color-ramp fits support +sin
    // for the stored 45-degree fill, after applying scene rotation.
    // Prefer the candidate serialized span in VIEW units. Its semantics
    // remain provisional; fall back to the box projection if implausible.
    const QPointF direction(std::cos(object.headlineGradientAngle),
                            std::sin(object.headlineGradientAngle));
    const auto center = object.bounds.center();
    const double projected = std::abs(direction.x())*object.bounds.width() +
                             std::abs(direction.y())*object.bounds.height();
    const double recorded = 1.25*object.headlineGradientSpanRaw;
    const double span = std::isfinite(recorded) && projected>0 &&
                        recorded >= projected/16.0 && recorded <= projected*16.0
                        ? recorded : projected;
    const double half = span/2.0;
    QLinearGradient gradient(center-half*direction, center+half*direction);
    gradient.setStops(object.headlineGradientStops);
    return gradient;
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
        const QFont font = headlineRenderFont(object);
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
            if (object.headlineWarpKind==2 && object.headlineWarpPreset==59)
                glyphs=taperedHeadlinePath(glyphs,object.bounds);

            // Approximate the observed colored extrusion behind the face.
            // Signed displacement scale is provisional (normalized Q15).
            if (object.headlineEffectKind==1 && object.headlineEffectMode==5 &&
                !object.headlineEffectStops.isEmpty()) {
                const QPointF delta(object.bounds.width()*object.headlineEffectXRaw/32768.0,
                                   -object.bounds.height()*object.headlineEffectYRaw/32768.0);
                constexpr int layers=32;
                for (int i=layers;i>=1;--i) {
                    const double t=double(i)/layers;
                    QTransform offset;
                    offset.translate(delta.x()*t,delta.y()*t);
                    painter.fillPath(offset.map(glyphs),sampleStops(object.headlineEffectStops,t));
                }
            }
            if (object.headlineGradientStops.isEmpty()) {
                painter.fillPath(glyphs,object.headlineColor);
            } else {
                const auto gradient = headlineRenderGradient(object);
                painter.fillPath(glyphs,QBrush(gradient));
            }
            // Candidate outline modes: plain=1, outlined=4, SO COOL=2,
            // CONSUME=17. Approximate widths in object coordinates only.
            if (object.headlineStrokeColor.isValid() &&
                (object.headlineStrokeKind == 2 || object.headlineStrokeKind == 4 ||
                 object.headlineStrokeKind == 17)) {
                const double fraction = object.headlineStrokeKind == 17 ? 0.008 :
                    0.012 * qBound(1, int(object.headlineStrokeWidthRaw), 6);
                QPen pen(object.headlineStrokeColor, object.bounds.height()*fraction);
                pen.setJoinStyle(Qt::RoundJoin);
                painter.strokePath(glyphs,pen);
            }
            painter.restore();
            return;
        }
    }
    paintGraphicPlaceholder(painter,object);
}

} // namespace avryj_printshop::pmw_detail
