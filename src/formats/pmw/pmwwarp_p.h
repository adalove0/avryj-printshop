#pragma once
#include <QPainterPath>
#include <QPolygonF>
#include <QTransform>
#include <algorithm>
#include <cmath>

namespace printworks::pmw_detail {
// Provisional arch envelope, not the recovered PMW control-point algorithm.
// Subdivide long straight edges as well as curves: a nonlinear map cannot
// generally preserve either as a single segment. Preserve contour winding.
inline QPainterPath archPath(const QPainterPath &source, const QRectF &box,
                             bool up, double amount)
{
    if (box.isEmpty() || !std::isfinite(amount)) return source;
    amount = std::clamp(amount, 0.0, 0.8);
    QPainterPath result;
    result.setFillRule(source.fillRule());
    const auto map = [&](QPointF p) {
        const double u = std::clamp((p.x()-box.left())/box.width(),0.0,1.0);
        const double v = (p.y()-box.top())/box.height();
        const double edge = (2*u-1)*(2*u-1);
        return QPointF(p.x(), box.top()+box.height()*((1-amount)*v +
                       amount*(up ? edge : 1-edge)));
    };
    // Flatten in a smaller coordinate space for bounded curve subdivision.
    // One eighth scale before flattening, then restore native units.
    const auto polys = source.toSubpathPolygons(QTransform::fromScale(0.125,0.125));
    for (const auto &poly : polys) {
        if (poly.isEmpty()) continue;
        QPointF previous = poly.first()*8.0;
        result.moveTo(map(previous));
        for (qsizetype i=1;i<poly.size();++i) {
            const QPointF next = poly.at(i)*8.0;
            const int steps = int(std::clamp(std::ceil(std::abs(next.x()-previous.x())/
                                                box.width()*64.0),1.0,64.0));
            for (int k=1;k<=steps;++k)
                result.lineTo(map(previous+(next-previous)*(double(k)/steps)));
            previous=next;
        }
        result.closeSubpath(); // glyph contours are closed
    }
    return result;
}
}
