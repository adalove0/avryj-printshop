#include "pmwrender_p.h"
#include "pmwwarp_p.h"
#include <QGlyphRun>
#include <QRawFont>
#include <QTransform>
#include <QFont>
#include <QFontDatabase>
#include <QPen>
#include <QTextLayout>
#include <QTextCharFormat>
#include <QTextOption>
#include <QtMath>
#include <algorithm>
#include <cmath>

namespace avryj_printshop::pmw_detail {

QFont textRenderFont(const PmwTextStyle &style, double scaleY)
{
    QFont font(style.fontFamily);
    // Some legacy records encode a face name as the family. Qt may
    // otherwise fall back to an unrelated regular face.
    const auto family = style.fontFamily;
    const auto extraBold = family.endsWith(" ExtraBold", Qt::CaseInsensitive)
                        || family.endsWith(" Extra Bold", Qt::CaseInsensitive);
    if (extraBold) {
        QString base = family;
        base.chop(family.endsWith(" Extra Bold", Qt::CaseInsensitive) ? 11 : 10);
        const auto families = QFontDatabase::families();
        if (!families.contains(family, Qt::CaseInsensitive))
            font.setFamily(base);
    }

    const double size =
        style.pointSize * 25.0 * scaleY;

    // Prevent malformed documents from requesting
    // absurdly large font allocations.
    const int pixelSize =
        std::isfinite(size)
            ? qRound(std::clamp(
                  size, 1.0, 16384.0))
            : 900;

    font.setPixelSize(pixelSize);

    font.setWeight(extraBold ? QFont::ExtraBold :
                   (style.bold ? QFont::Bold : QFont::Normal));
    font.setItalic(style.italic);
    font.setUnderline(style.underline);

    return font;
}

static QTextCharFormat makeTextFormat(const PmwTextStyle &style, double scaleY)
{
    const QFont font = textRenderFont(style, scaleY);
    QTextCharFormat format;

    format.setFont(font);

    format.setProperty(
        QTextFormat::FontPixelSize,
        font.pixelSize()
    );

    format.setForeground(style.color);
    if (style.outline && style.outlineWidth > 0 &&
        style.outlineWidth <= 1800) {
        QPen outline(style.outlineColor, style.outlineWidth);
        outline.setJoinStyle(Qt::RoundJoin);
        format.setTextOutline(outline);
    }

    return format;
}

void paintText(
    QPainter &painter,
    const PmwSceneObject &object,
    const QSizeF & /*pageSize*/)
{
    qsizetype firstSpan = 0;
    for (const auto &line : object.lines)
    {
        for (const auto &fragment :
             line.fragments)
        {
            if (fragment.characterCount == 0)
                continue;

            // Only the observed drawable text
            // and whitespace fragment kinds.
            const auto kind =
                fragment.kind & 0xffff;

            if (kind != 0 && kind != 1)
                continue;

            const qsizetype start =
                fragment.textOffset;

            const qsizetype end =
                start + fragment.characterCount;

            const QString text =
                object.text.mid(
                    start,
                    fragment.characterCount
                );

            if (text.isEmpty())
                continue;

            QList<QTextLayout::FormatRange> formats;

            while (firstSpan < object.textSpans.size() &&
                   object.textSpans[firstSpan].textOffset + object.textSpans[firstSpan].characterCount <= start)
                ++firstSpan;
            for (qsizetype i = firstSpan; i < object.textSpans.size(); ++i)
            {
                const auto &span = object.textSpans[i];
                if (span.textOffset >= end) break;
                const qsizetype spanEnd =
                    span.textOffset +
                    span.characterCount;

                const qsizetype overlapStart =
                    std::max(
                        start,
                        span.textOffset
                    );

                const qsizetype overlapEnd =
                    std::min(end, spanEnd);

                if (overlapStart >= overlapEnd)
                    continue;

                QTextLayout::FormatRange range;

                range.start =
                    int(overlapStart - start);

                range.length =
                    int(overlapEnd - overlapStart);

                range.format =
                    makeTextFormat(span.style, object.textScaleY);

                formats.append(range);
            }

            QFont baseFont;
            baseFont.setPixelSize(900);

            QTextLayout layout(text, baseFont);

            QTextOption option;
            option.setWrapMode(
                QTextOption::NoWrap
            );

            layout.setTextOption(option);
            layout.setFormats(formats);

            layout.beginLayout();

            QTextLine shapedLine =
                layout.createLine();

            if (!shapedLine.isValid())
            {
                layout.endLayout();
                continue;
            }

            shapedLine.setLineWidth(1e8);
            shapedLine.setPosition(
                QPointF(0, 0)
            );

            layout.endLayout();

            const bool archUp = object.textWarpName == QStringLiteral("Arch Up");
            const bool archDown = object.textWarpName == QStringLiteral("Arch Down");
            // In the observed warped titles each drawable fragment has a
            // single uniform format. Mixed-format warps still use flat text.
            if ((archUp || archDown) && formats.size() == 1 && kind == 0 &&
                !formats.first().format.fontUnderline()) {
                const double actual = shapedLine.horizontalAdvance();
                const double candidate = actual > 0 ? fragment.advance / actual : 1.0;
                const double fit = std::isfinite(candidate) && candidate >= 0.02 &&
                    candidate <= 50.0 ? candidate : 1.0;
                QPainterPath glyphs;
                glyphs.setFillRule(Qt::WindingFill);
                bool complete = true;
                for (const auto &run : layout.glyphRuns()) {
                    const auto font = run.rawFont();
                    const auto indexes = run.glyphIndexes();
                    const auto positions = run.positions();
                    if (!font.isValid() || indexes.size() != positions.size()) {
                        complete = false; break;
                    }
                    for (qsizetype i=0;i<indexes.size();++i) {
                        QTransform move;
                        move.translate(positions[i].x(),positions[i].y()-shapedLine.ascent());
                        glyphs.addPath(move.map(font.pathForGlyph(indexes[i])));
                    }
                }
                if (complete && !glyphs.isEmpty()) {
                    QTransform place;
                    place.translate(object.bounds.left()+fragment.x,
                                    object.bounds.top()+line.baseline);
                    place.scale(fit,1.0);
                    glyphs = recordedArchPath(place.map(glyphs),object.bounds,
                                              object.textWarpData,archUp);
                    const auto format = formats.first().format;
                    painter.fillPath(glyphs,format.foreground());
                    auto pen = format.textOutline();
                    if (format.hasProperty(QTextFormat::TextOutline) &&
                        pen.style() != Qt::NoPen && pen.widthF() > 0) {
                        // Provisional: full vertical font scaling made outlines too thick.
                        pen.setWidthF(pen.widthF()*std::sqrt(object.textScaleY));
                        painter.strokePath(glyphs,pen);
                    }
                    continue;
                }
            }
            painter.save();

            painter.translate(
                object.bounds.left() +
                    fragment.x,
                object.bounds.top() +
                    line.baseline
            );

            // Match the original horizontal advance, including when
            // the installed font differs. Keep cached baseline and x.
            const double actual = shapedLine.horizontalAdvance();
            if (fragment.advance > 0 && actual > 0 && std::isfinite(actual)) {
                const double fit = fragment.advance / actual;
                if (fit >= 0.02 && fit <= 50.0)
                    painter.scale(fit, 1.0);
            }

            layout.draw(
                &painter,
                QPointF(
                    0,
                    -shapedLine.ascent()
                )
            );

            painter.restore();
        }
    }
}

} // namespace avryj_printshop::pmw_detail
