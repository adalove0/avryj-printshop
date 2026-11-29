#include "pmwrender_p.h"
#include "pmwwarp_p.h"
#include <QFont>
#include <QPainterPath>
#include <QPainterPathStroker>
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
    // Isolated XP bold/italic controls establish 1 and 2 respectively.
    // Exact installed-font outlines and synthesis can still differ.
    if (object.headlineWeightRaw == 1) font.setWeight(QFont::Bold);
    if (object.headlineSlantRaw == 2) font.setItalic(true);
    font.setPixelSize(1000);
    return font;
}

// Some font engines expose the regular vector path even when Bold is
// requested (native HOOH controls are pixel-identical). Only synthesize
// weight when the actual paths agree; do not embolden a distinct bold face.
QPainterPath headlineBoldFallback(const QPainterPath &requested,
                                   const QPainterPath &regular,
                                   bool *applied)
{
    if (applied) *applied=false;
    if (requested.isEmpty() || requested!=regular) return requested;
    const double height=requested.boundingRect().height();
    if (!std::isfinite(height) || height<=0) return requested;
    // XP-to-XP mask fits in unstretched glyph space suggest a radial
    // expansion of 0.019–0.024 of ink height. Use a shared candidate
    // 0.022, before fitting to the stored bounds or applying the warp.
    QPainterPathStroker stroker;
    stroker.setWidth(2*0.022*height);
    stroker.setJoinStyle(Qt::RoundJoin);
    stroker.setCapStyle(Qt::RoundCap);
    const auto bold=requested.united(stroker.createStroke(requested));
    if (bold.isEmpty()) return requested;
    if (applied) *applied=true;
    return bold;
}

QPainterPath headlineGlyphPath(const PmwSceneObject &object, bool *applied)
{
    if (applied) *applied=false;
    const auto font=headlineRenderFont(object);
    QPainterPath requested;
    requested.addText(QPointF(),font,object.headlineText);
    if (object.headlineWeightRaw!=1 || requested.isEmpty()) return requested;
    QFont regularFont=font;
    regularFont.setWeight(QFont::Normal);
    QPainterPath regular;
    regular.addText(QPointF(),regularFont,object.headlineText);
    return headlineBoldFallback(requested,regular,applied);
}

// Mode 1/5 controls keep their combined rectangle fixed. The horizontal
// displacement remains almost constant when width doubles. A candidate
// absolute VIEW-unit model (2 * stored scalar * raw vector) predicts the
// measured horizontal inset within ~2 pixels in the XP 150 dpi exports.
// The vertical control is less exact; do not claim calibrated depth units.
QPointF headlineDepthDelta(const PmwSceneObject &object)
{
    if (object.headlineEffectKind!=1 || object.headlineEffectMode!=5 ||
        object.headlineEffectStops.isEmpty()) return {};
    if (!(object.headlineEffectScalar>0 && object.headlineEffectScalar<=1)) return {};
    const double scale=2.0*1.25*object.headlineEffectScalar;
    const QPointF delta(scale*object.headlineEffectXRaw,-scale*object.headlineEffectYRaw);
    if (std::abs(delta.x())>=object.bounds.width()*0.8 ||
        std::abs(delta.y())>=object.bounds.height()*0.8) return {};
    return delta;
}

QRectF headlineFaceBounds(const PmwSceneObject &object)
{
    const auto delta=headlineDepthDelta(object);
    return object.bounds.adjusted(qMax(0.0,-delta.x()),qMax(0.0,-delta.y()),
                                  -qMax(0.0,delta.x()),-qMax(0.0,delta.y()));
}

// XP kind 2 controls preserve the combined rectangle and retain the
// face instead of consuming it. A mask fit against the plain 4 x 2 in
// specimen yields ~1.75 and 8 px radial border widths at 291 px height.
// Only the two measured presets use this candidate model.
double headlineOutlineInset(const PmwSceneObject &object)
{
    if (object.headlineStrokeKind!=2 || !object.headlineStrokeColor.isValid()) return 0;
    double fraction=0;
    if (object.headlineStrokeWidthRaw==1) fraction=1.75/291.0;
    if (object.headlineStrokeWidthRaw==3) fraction=8.0/291.0;
    const auto face=headlineFaceBounds(object);
    const double inset=object.bounds.height()*fraction;
    return inset>0 && inset<qMin(face.width(),face.height())/2 ? inset : 0;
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
        QPainterPath glyphs = headlineGlyphPath(object);
        const auto bounds = glyphs.boundingRect();
        if (!bounds.isEmpty()) {
            painter.save();
            QTransform fit;
            const double outlineInset=headlineOutlineInset(object);
            const QRectF face=headlineFaceBounds(object).adjusted(
                outlineInset,outlineInset,-outlineInset,-outlineInset);
            double sx=face.width()/bounds.width(), sy=face.height()/bounds.height();
            if (!object.headlineWarpEnabled && object.headlineWarpKind==0 && object.headlineWarpPreset==1) {
                sx=sy=qMin(sx,sy); // unwarped straight path: preserve font aspect
            }
            fit.translate(face.center().x()-bounds.width()*sx/2,
                          face.center().y()-bounds.height()*sy/2);
            fit.scale(sx,sy);
            fit.translate(-bounds.left(), -bounds.top());
            glyphs = fit.map(glyphs);
            if (object.headlineWarpEnabled && object.headlineWarpKind==2) {
                if (object.headlineWarpPreset==59)
                    // Artist silhouette fit, not a decoded preset definition.
                    glyphs=taperedHeadlinePath(glyphs,face,0.30,false,0.95);
                else if (object.headlineWarpPreset==32 || object.headlineWarpPreset==33)
                    glyphs=taperedHeadlinePath(glyphs,face,0.542,object.headlineWarpPreset==32);
            }

            // Approximate the observed colored extrusion inside the combined box.
            const QPointF delta=headlineDepthDelta(object);
            if (!delta.isNull()) {
                constexpr int layers=64;
                for (int i=layers;i>=1;--i) {
                    const double t=double(i)/layers;
                    QTransform offset;
                    offset.translate(delta.x()*t,delta.y()*t);
                    painter.fillPath(offset.map(glyphs),sampleStops(object.headlineEffectStops,t));
                }
            }
            if (outlineInset>0) {
                QPen pen(object.headlineStrokeColor,2*outlineInset);
                pen.setJoinStyle(Qt::RoundJoin);
                painter.strokePath(glyphs,pen);
            }
            if (object.headlineGradientStops.isEmpty()) {
                painter.fillPath(glyphs,object.headlineColor);
            } else {
                const auto gradient = headlineRenderGradient(object);
                painter.fillPath(glyphs,QBrush(gradient));
            }
            // Candidate outline modes: plain=1, outlined=4, SO COOL=2,
            // CONSUME=17. Approximate widths in object coordinates only.
            if (outlineInset==0 && object.headlineStrokeColor.isValid() &&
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
