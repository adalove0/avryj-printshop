#pragma once

#include <avryj-printshop/pmwpreviewrenderer.h>
#include <avryj-printshop/output.h>

#include <QWidget>
#include <QPainter>
#include <QWheelEvent>
#include <cmath>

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

    void setScene(avryj_printshop::PmwScene scene)
    {
        m_scene = std::move(scene);
        resetZoom();
    }

    const avryj_printshop::PmwScene *scene() const { return m_scene ? &*m_scene : nullptr; }

    void setShowBounds(bool enabled)
    {
        m_showBounds = enabled;
        update();
    }

    void resetZoom() {m_zoom=1;setMinimumSize(200,200);update();}
    void zoomBy(double factor) {
        if(!m_scene)return;
        m_zoom=std::clamp(m_zoom*factor,1.0,8.0);
        if(m_zoom<=1.0){resetZoom();return;}
        const auto available=parentWidget()?parentWidget()->size():size();
        const auto page=m_scene->paperSizeMm;
        if(page.isEmpty())return;
        const auto scale=std::min(available.width()/page.width(),available.height()/page.height());
        setMinimumSize(std::max(200,qRound(page.width()*scale*m_zoom)+48),std::max(200,qRound(page.height()*scale*m_zoom)+48));update();
    }
protected:
    void wheelEvent(QWheelEvent *e) override {
        if(e->modifiers()&Qt::ControlModifier){zoomBy(std::pow(1.25,e->angleDelta().y()/120.0));e->accept();}else QWidget::wheelEvent(e);
    }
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
                "Open artwork"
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

        const auto pageSize = m_scene->paperSizeMm;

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

        avryj_printshop::Output::paint(painter, *m_scene, avryj_printshop::OutputArea::Paper, scale, scale, m_showBounds);
    }

private:
    std::optional<avryj_printshop::PmwScene> m_scene;

    double m_zoom=1.0;
    bool m_showBounds = false;
};
