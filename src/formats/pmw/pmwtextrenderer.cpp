#include "pmwrender_p.h"
#include <QFont>
#include <QTextLayout>
#include <QTextCharFormat>
#include <QTextOption>
#include <QtMath>
#include <algorithm>
#include <cmath>

namespace printworks::pmw_detail {

static QTextCharFormat makeTextFormat(
    const PmwTextStyle &style)
{
    QFont font(style.fontFamily);

    const double size =
        style.pointSize * 25.0;

    // Prevent malformed documents from requesting
    // absurdly large font allocations.
    const int pixelSize =
        std::isfinite(size)
            ? qRound(std::clamp(
                  size, 1.0, 16384.0))
            : 900;

    font.setPixelSize(pixelSize);

    font.setBold(style.bold);
    font.setItalic(style.italic);
    font.setUnderline(style.underline);

    QTextCharFormat format;

    format.setFont(font);

    format.setProperty(
        QTextFormat::FontPixelSize,
        pixelSize
    );

    format.setForeground(style.color);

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
                    makeTextFormat(span.style);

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

            painter.save();

            painter.translate(
                object.bounds.left() +
                    fragment.x,
                object.bounds.top() +
                    line.baseline
            );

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

} // namespace printworks::pmw_detail
