#pragma once

#include <printworks/pmwpreviewrenderer.h>

#include <QWidget>
#include <QPainter>

#include <optional>
#include <algorithm>
#include <utility>

class PreviewWidget : public QWidget
{
public:
    explicit PreviewWidget(
        QWidget *parent = nullptr)
        : QWidget(parent)
    {
        setMinimumSize(200, 200);
    }

    void setScene(printworks::PmwScene scene)
    {
        m_scene = std::move(scene);
        update();
    }

    void setShowBounds(bool enabled)
    {
        m_showBounds = enabled;
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);

        painter.fillRect(
            rect(),
            QColor(65, 65, 70)
        );

        if (!m_scene)
        {
            painter.setPen(Qt::white);

            painter.drawText(
                rect(),
                Qt::AlignCenter,
                "Open a Print Shop document"
            );

            return;
        }

        constexpr double margin = 24.0;

        const QSizeF available(
            width() - 2 * margin,
            height() - 2 * margin
        );

        if (available.isEmpty())
            return;

        const auto pageSize =
            m_scene->pageSize;

        if (pageSize.isEmpty())
            return;

        const double scale = std::min(
            available.width()
                / pageSize.width(),
            available.height()
                / pageSize.height()
        );

        const QSizeF scaledSize =
            pageSize * scale;

        const QPointF origin(
            (width() - scaledSize.width()) / 2,
            (height() - scaledSize.height()) / 2
        );

        painter.translate(origin);

        painter.scale(scale, scale);

        printworks::PmwPreviewRenderer::paint(
            painter,
            *m_scene,
            m_showBounds
        );
    }

private:
    std::optional<printworks::PmwScene> m_scene;

    bool m_showBounds = true;
};
