#pragma once

#include <avryj-printshop/pmwscenereader.h>
#include "../../core/binaryreader.h"
#include <QTransform>
#include <optional>
#include <cmath>
#include <algorithm>

namespace avryj_printshop::pmw_detail {

// A deliberately bounded interpreter of the placeable WMF subset used
// by the observed Print Shop clipart. No GDI or external program executes.
inline QList<PmwMetafilePrimitive> decodeWmf(const QByteArray &data,
                                            const QRectF &bounds)
{
    const BinaryReader r(data);
    auto require = [](bool ok, const char *message) {
        if (!ok) throw std::runtime_error(message);
    };
    require(r.size() >= 40 && r.u32(0) == 0x9ac6cdd7,
            "Not a placeable WMF");
    require(r.u16(24) == 9 && (r.u16(22) == 1 || r.u16(22) == 2),
            "Invalid WMF header");
    const quint64 end64 = 22 + 2*quint64(r.u32(28));
    require(end64 >= 40 && end64 <= quint64(r.size()), "Invalid WMF size");
    const qsizetype end = qsizetype(end64);
    const auto signed16 = [](quint16 v) { return v < 32768 ? int(v) : int(v)-65536; };
    const auto coord = [&](qsizetype o) { return signed16(r.u16(o)); };
    const auto color = [](const BinaryReader &p, qsizetype o) {
        return QColor(p.u8(o), p.u8(o+1), p.u8(o+2));
    };
    struct Handle { bool isPen = false; QPen pen; QBrush brush; };
    const auto slotCount = r.u16(32);
    require(slotCount <= 4096, "WMF object table limit");
    QList<std::optional<Handle>> slotsTable(slotCount);
    auto add = [&](const Handle &h) {
        for (auto &slot : slotsTable) if (!slot) { slot=h; return; }
        throw std::runtime_error("WMF object table full");
    };
    // Window coordinates map into the PMW object's local bounds.
    double x0=coord(6), y0=coord(8);
    double dx=coord(10)-x0, dy=coord(12)-y0;
    QPen pen(Qt::black,0);
    QBrush brush(Qt::white);
    Qt::FillRule fillRule = Qt::OddEvenFill;
    QList<PmwMetafilePrimitive> result;
    quint64 pointCount = 0;
    qsizetype cursor=40;
    bool eof=false;
    while (cursor < end) {
        require(end-cursor >= 6, "Truncated WMF record");
        const quint64 bytes64=2*quint64(r.u32(cursor));
        require(bytes64>=6 && bytes64<=quint64(end-cursor), "Invalid WMF record length");
        const auto bytes=qsizetype(bytes64);
        const auto op=r.u16(cursor+4);
        const BinaryReader p(r.bytes(cursor+6,bytes-6));
        cursor+=bytes;
        auto c=[&](qsizetype o){return signed16(p.u16(o));};
        switch(op) {
        case 0x0000:
            require(p.size()==0 && cursor==end, "Invalid WMF terminator");
            eof=true; break;
        case 0x0103: // MM_ANISOTROPIC only, in this corpus.
            require(p.u16(0)==8, "Unsupported WMF mapping mode"); break;
        case 0x020b: y0=c(0); x0=c(2); break;
        case 0x020c: dy=c(0); dx=c(2); break;
        case 0x0106:
            require(p.u16(0)==1 || p.u16(0)==2, "Unsupported WMF polygon fill mode");
            fillRule=p.u16(0)==2 ? Qt::WindingFill : Qt::OddEvenFill; break;
        case 0x0104: // R2_COPYPEN
            require(p.u16(0)==13, "Unsupported WMF raster operation"); break;
        case 0x0102: // Background mode, no text or hatch in this subset.
            require(p.u16(0)==1 || p.u16(0)==2, "Unsupported WMF background mode"); break;
        case 0x0105: // Stretch mode, unused for polygon-only files.
        case 0x0201: // Background color, unused for solid brushes.
        case 0x012e: // Text alignment, unused for polygon-only files.
            p.u16(0); break;
        case 0x02fc: {
            const auto style=p.u16(0);
            p.u16(6);
            require(style==0 || style==1, "Unsupported WMF brush style");
            Handle h; h.brush=style==1 ? QBrush(Qt::NoBrush) : QBrush(color(p,2));
            add(h); break;
        }
        case 0x02fa: {
            const auto style=p.u16(0);
            require(style==0 || style==5, "Unsupported WMF pen style");
            Handle h; h.isPen=true;
            h.pen=style==5 ? QPen(Qt::NoPen) : QPen(color(p,6),std::abs(c(2)));
            add(h); break;
        }
        case 0x012d: {
            const auto index=p.u16(0);
            require(index<slotsTable.size() && slotsTable[index].has_value(), "Invalid WMF select index");
            const auto &h=*slotsTable[index];
            if (h.isPen) pen=h.pen; else brush=h.brush;
            break;
        }
        case 0x01f0: {
            const auto index=p.u16(0);
            require(index<slotsTable.size() && slotsTable[index].has_value(), "Invalid WMF delete index");
            slotsTable[index].reset(); break;
        }
        case 0x0324: { // Polygon; each polygon retains its own appearance.
            const auto count=p.u16(0);
            require(count>=2 && p.size()==2+4*qsizetype(count), "Invalid WMF polygon");
            require(dx!=0 && dy!=0 && bounds.isValid(), "Invalid WMF window extent");
            pointCount+=count;
            require(pointCount<=2000000 && result.size()<100000, "WMF geometry limit exceeded");
            QPainterPath path;
            path.setFillRule(fillRule);
            for (qsizetype i=0;i<count;++i) {
                const QPointF point(bounds.left()+(c(2+4*i)-x0)*bounds.width()/dx,
                                    bounds.top()+(c(4+4*i)-y0)*bounds.height()/dy);
                if (!i) path.moveTo(point); else path.lineTo(point);
            }
            path.closeSubpath();
            QPen mapped=pen;
            // GDI zero-width pens are device hairlines. Nonzero widths
            // use the mean scale as an approximation for stretched art.
            if (mapped.style()!=Qt::NoPen && mapped.widthF()>0)
                mapped.setWidthF(mapped.widthF()*std::sqrt(std::abs(bounds.width()/dx*bounds.height()/dy)));
            result.append(PmwMetafilePrimitive{path,brush,mapped});
            break;
        }
        default:
            throw std::runtime_error("Unsupported WMF opcode");
        }
        if (eof) break;
    }
    require(eof && !result.isEmpty(), "Empty or unterminated WMF");
    return result;
}
} // namespace avryj_printshop::pmw_detail
