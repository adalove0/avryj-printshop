#pragma once
#include <QPainterPath>
#include "../../core/binaryreader.h"
#include <array>
#include <QPolygonF>
#include <QTransform>
#include <algorithm>
#include <cmath>

namespace avryj_printshop::pmw_detail {
// Glyph contours are closed. Subdivide edges as well as curves before
// applying a nonlinear mapping, preserving holes and contour winding.
template<typename Mapper>
inline QPainterPath warpContours(const QPainterPath &source, const QRectF &box,
                                 Mapper map)
{
    if (box.isEmpty()) return source;
    QPainterPath result;
    result.setFillRule(source.fillRule());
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

inline QPainterPath archPath(const QPainterPath &source, const QRectF &box,
                             bool up, double amount)
{
    if (box.isEmpty() || !std::isfinite(amount)) return source;
    amount = std::clamp(amount, 0.0, 0.8);
    return warpContours(source, box, [&](QPointF p) {
        const double u = std::clamp((p.x()-box.left())/box.width(),0.0,1.0);
        const double v = (p.y()-box.top())/box.height();
        const double edge = (2*u-1)*(2*u-1);
        return QPointF(p.x(), box.top()+box.height()*((1-amount)*v +
                       amount*(up ? edge : 1-edge)));
    });
}

struct EnvelopeEdge {
    std::array<QPointF,4> points{};
    bool cubic = false;
    QPointF at(double t) const {
        if (!cubic) return (1-t)*points[0]+t*points[1];
        const double z = 1-t;
        return z*z*z*points[0]+3*z*z*t*points[1]+3*z*t*t*points[2]+t*t*t*points[3];
    }
    // Evaluate at a horizontal position, rather than assuming t == x.
    double yAt(double x) const {
        double low=0, high=1;
        const bool ascending = at(1).x()>at(0).x();
        for (int i=0;i<24;++i) {
            const double mid=(low+high)/2;
            if ((at(mid).x()<x)==ascending) low=mid; else high=mid;
        }
        return at((low+high)/2).y();
    }
};

// Empirical interpretation of the two observed named presets. Each
// boundary contains either two endpoints or four cubic control points.
// Other edge selectors and records have not been identified.
inline bool readArchEnvelope(QByteArrayView raw, bool up,
                             EnvelopeEdge &top, EnvelopeEdge &bottom)
{
    if (raw.size()<0x90) return false;
    const BinaryReader r(raw);
    if (r.u16(0)!=140 || (r.u16(2)!=1 && !(up && r.u16(2)==2)) ||
        r.u16(0x4a)!=(up?2:0)) return false;
    auto readEdge = [&](qsizetype offset, bool cubic, EnvelopeEdge &edge) {
        edge.cubic=cubic;
        const int n=cubic?4:2;
        for (int i=0;i<n;++i) {
            const double x=r.i32(offset+i*8)/1000.0;
            // The second Y of a straight boundary ends with a 16-bit
            // coordinate; the following high word can contain unrelated
            // data (including ASCII remnants in the new Arch Up controls).
            const double y=(!cubic && i==1
                ? r.u16(offset+i*8+4) : r.i32(offset+i*8+4))/1000.0;
            if (x<0 || x>1 || y<0 || y>1) return false;
            edge.points[i]=QPointF(x,y);
        }
        const bool ascending=edge.points[n-1].x()>edge.points[0].x();
        if (edge.points[0].x()!=(ascending?0:1) ||
            edge.points[n-1].x()!=(ascending?1:0)) return false;
        for (int i=1;i<n;++i)
            if (ascending ? edge.points[i].x()<edge.points[i-1].x()
                          : edge.points[i].x()>edge.points[i-1].x()) return false;
        return true;
    };
    return readEdge(0x0a,!up,top) && readEdge(0x4e,up,bottom);
}

inline QPainterPath recordedArchPath(const QPainterPath &source, const QRectF &box,
                                     QByteArrayView data, bool up)
{
    if (box.isEmpty()) return source;
    EnvelopeEdge top,bottom;
    if (!readArchEnvelope(data,up,top,bottom))
        return archPath(source,box,up,0.30);
    return warpContours(source,box,[&](QPointF p) {
        const double u=std::clamp((p.x()-box.left())/box.width(),0.0,1.0);
        const double v=(p.y()-box.top())/box.height();
        const double t=top.yAt(u), b=bottom.yAt(u);
        return QPointF(p.x(),box.top()+box.height()*(t+(b-t)*v));
    });
}

// Preset 59: visual hypothesis from the supplied reference, not a
// recovered preset definition. The right-hand glyphs are taller.
// The artist reference, unrotated into object coordinates, supports a
// fixed vertical centerline rather than a fixed lower edge. The scale
// ramp remains provisional; callers select endpoints for each preset.
inline QPainterPath taperedHeadlinePath(const QPainterPath &source, const QRectF &box,
                                         double minimum=0.40, bool reverse=false,
                                         double maximum=1.0)
{
    if (box.isEmpty()) return source;
    return warpContours(source,box,[&](QPointF p) {
        const double x=std::clamp((p.x()-box.left())/box.width(),0.0,1.0);
        const double u=reverse?1-x:x;
        const double v=(p.y()-box.top())/box.height();
        return QPointF(p.x(),box.top()+box.height()*(0.5+(v-0.5)*(minimum+(maximum-minimum)*u)));
    });
}
}
