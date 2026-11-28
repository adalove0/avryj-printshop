#pragma once

#include "../../core/binaryreader.h"

#include <QColor>
#include <QBrush>
#include <QLinearGradient>
#include <QPainterPath>
#include <QPen>
#include <QTransform>
#include <QByteArray>
#include <QRectF>
#include <bit>
#include <cmath>
#include <stdexcept>

namespace avryj_printshop {

struct PmwPathGraphic
{
    QPainterPath path; // Unrotated scene coordinates.
    QBrush brush{Qt::NoBrush};
    QColor fill;       // Invalid means no fill.
    QPen stroke{Qt::NoPen};
    quint32 fillKind = 0;
    quint16 strokeKind = 0;
    quint16 strokeWidthRaw = 0;
    bool appearanceSupported = true;
};

class PmwPath
{
public:
    static PmwPathGraphic decode(const QByteArray &payload,
                                 const QRectF &bounds)
    {
        constexpr qsizetype Base = 0x78;
        constexpr qsizetype EntrySize = 32;
        constexpr qsizetype DirectorySize = 6 * EntrySize;
        const BinaryReader r(payload);
        if (payload.size() < Base + DirectorySize ||
            payload.mid(0x7c, 5) != QByteArray("Path\0", 5))
            throw std::runtime_error("Invalid PMW Path object");

        const qsizetype dir = payload.size() - DirectorySize;
        if (payload.mid(dir, 4) != "CODC" ||
            payload.mid(dir + 5 * EntrySize, 4) != "PMOC")
            throw std::runtime_error("Unknown PMW Path directory");

        auto section = [&](const QByteArray &tag) -> QByteArray {
            for (qsizetype i = 0; i < 5; ++i) {
                const qsizetype e = dir + i * EntrySize;
                if (payload.mid(e, 4) != tag)
                    continue;
                const qsizetype start = Base + qsizetype(r.u32(e + 12));
                const qsizetype length = r.u32(e + 16);
                if (start > dir || length > dir - start || length < 0x38)
                    throw std::runtime_error("Invalid PMW Path section range");
                const QByteArray data = payload.mid(start, length);
                if (data.mid(0x0c, 8) != "5DSPCODR")
                    throw std::runtime_error("Invalid PMW Path section header");
                return data;
            }
            throw std::runtime_error("Missing PMW Path section");
        };

        const QByteArray pathData = section("HTAP");
        const BinaryReader p(pathData);
        const qsizetype commandCount = p.u32(0x38);
        constexpr qsizetype Commands = 0x3c;
        if (commandCount > (pathData.size() - Commands) / 2)
            throw std::runtime_error("Invalid PMW path command count");
        const qsizetype countOffset = Commands + 2 * commandCount;
        const qsizetype pointCount = p.u32(countOffset);
        const qsizetype points = countOffset + 4;
        if (pointCount > (pathData.size() - points) / 8)
            throw std::runtime_error("Invalid PMW path point count");
        const qsizetype tail = points + 8 * pointCount;
        p.bytes(tail, 48); // Extents (24 bytes), then six floats.

        const double maxX = p.i32(tail);
        const double maxY = p.i32(tail + 4);
        const double minX = p.i32(tail + 8);
        const double minY = p.i32(tail + 12);
        if (maxX <= minX || maxY <= minY || bounds.isEmpty())
            throw std::runtime_error("Degenerate PMW path bounds");

        qsizetype ci = 0, pi = 0;
        auto command = [&]() -> quint16 {
            if (ci >= commandCount)
                throw std::runtime_error("Truncated PMW path command");
            return p.u16(Commands + 2 * ci++);
        };
        auto point = [&]() -> QPointF {
            if (pi >= pointCount)
                throw std::runtime_error("Truncated PMW path points");
            const qsizetype off = points + 8 * pi++;
            const float x = std::bit_cast<float>(p.u32(off));
            const float y = std::bit_cast<float>(p.u32(off + 4));
            if (!std::isfinite(x) || !std::isfinite(y))
                throw std::runtime_error("Non-finite PMW path point");
            // Fit to the serialized intrinsic extents, not the control-point hull.
            // Y inversion is provisional pending reference-render comparison.
            const QPointF result(bounds.left() + (double(x) - minX) * bounds.width() / (maxX - minX),
                                 bounds.top() + (maxY - double(y)) * bounds.height() / (maxY - minY));
            if (!std::isfinite(result.x()) || !std::isfinite(result.y()))
                throw std::runtime_error("Non-finite transformed PMW point");
            return result;
        };

        PmwPathGraphic result;
        // Compound paths may intentionally cut holes in the artwork.
        result.path.setFillRule(Qt::OddEvenFill);
        bool started = false, ended = false;
        while (ci < commandCount && !ended) {
            switch (command()) {
            case 0:
                result.path.moveTo(point());
                started = true;
                break;
            case 1:
                if (!started) throw std::runtime_error("PMW close before move");
                result.path.closeSubpath();
                break;
            case 2: {
                if (!started) throw std::runtime_error("PMW line before move");
                const auto count = command();
                for (quint32 i = 0; i < count; ++i)
                    result.path.lineTo(point());
                break;
            }
            case 3: {
                if (!started) throw std::runtime_error("PMW curve before move");
                const auto count = command();
                for (quint32 i = 0; i < count; ++i) {
                    const QPointF a = point();
                    const QPointF b = point();
                    const QPointF end = point();
                    result.path.cubicTo(a, b, end);
                }
                break;
            }
            case 4:
                ended = true;
                break;
            default:
                throw std::runtime_error("Unknown PMW path command");
            }
        }
        if (!ended || ci != commandCount || pi != pointCount || !started)
            throw std::runtime_error("PMW path consumption mismatch");

        const QByteArray propData = section("PORP");
        const BinaryReader prop(propData);
        constexpr qsizetype Appearance = 0x38;
        result.fillKind = prop.u32(Appearance);
        qsizetype strokeOffset;
        switch (result.fillKind) {
        case 0:
            strokeOffset = Appearance + 4;
            break;
        case 1:
            result.fill = QColor::fromRgba64(prop.u16(Appearance + 4),
                                              prop.u16(Appearance + 6),
                                              prop.u16(Appearance + 8), 65535);
            result.brush = QBrush(result.fill);
            strokeOffset = Appearance + 10;
            break;
        case 2: {
            // Observed gradient form: stop count at 0x88, 14-byte stops:
            // 16-bit RGB, midpoint float, position float. Direction is
            // not decoded; use horizontal preview and report approximation.
            const auto count = prop.u32(0x88);
            if (!count || count > 256 || qsizetype(count)*14 > propData.size()-0x8c) {
                result.appearanceSupported = false;
                return result;
            }
            QLinearGradient gradient(bounds.topLeft(), bounds.topRight());
            for (quint32 i=0; i<count; ++i) {
                const auto off = 0x8c + qsizetype(i)*14;
                const float pos = std::bit_cast<float>(prop.u32(off+10));
                if (!std::isfinite(pos) || pos<0 || pos>1) {
                    result.appearanceSupported = false;
                    return result;
                }
                gradient.setColorAt(pos,QColor::fromRgba64(prop.u16(off),prop.u16(off+2),prop.u16(off+4),65535));
            }
            result.brush = QBrush(gradient);
            strokeOffset = 0x8c + qsizetype(count)*14;
            break;
        }
        default:
            result.appearanceSupported = false;
            return result; // Preserve geometry; do not invent a gradient.
        }
        result.strokeKind = prop.u16(strokeOffset);
        result.strokeWidthRaw = prop.u16(strokeOffset + 2);
        if (result.strokeKind == 1 || result.strokeKind == 6) {
            // The outline color is stored as 8-bit RGB (not the 16-bit fill).
            result.stroke = QPen(QColor(prop.u8(strokeOffset + 4),
                                        prop.u8(strokeOffset + 5),
                                        prop.u8(strokeOffset + 6)));
            // Width 6 in the cigarette artwork produces a 12-pixel border
            // at 150 dpi, consistent with six typographic points. One
            // point = 1800/72 native units. Zero denotes a hairline.
            // Join/cap and other stroke modes still need reference tests.
            result.stroke.setWidthF(25.0 * result.strokeWidthRaw);
        } else if (result.strokeKind != 0) {
            result.appearanceSupported = false;
        }
        return result;
    }
};

} // namespace avryj_printshop
