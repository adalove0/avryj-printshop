#include <printworks/pmwpreviewrenderer.h>

#include <QPainterPath>
#include <QFont>
#include <QPen>
#include <QTextLayout>
#include <QTextCharFormat>
#include <QTextOption>
#include <QtMath>
#include <cmath>

#include <algorithm>

namespace {

using namespace printworks;


QTextCharFormat makeTextFormat(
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

            for (const auto &span :
                 object.textSpans)
            {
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

void paintGraphicPlaceholder(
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

        if (object.vectorFill.isValid())
        {
            painter.setBrush(
                QBrush(object.vectorFill)
            );
        }
        else
        {
            painter.setBrush(Qt::NoBrush);
        }

        painter.drawPath(object.vectorPath);

        return;
    }

    if (!object.image.isNull())
    {
        painter.setRenderHint(
            QPainter::SmoothPixmapTransform,
            true
        );

        painter.drawImage(
            object.bounds,
            object.image
        );

        return;
    }

    paintGraphicPlaceholder(
        painter,
        object
    );
}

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

    for (const auto &object : scene.objects)
    {
        if (!object.bounds.isValid())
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
