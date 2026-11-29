#pragma once
#include <avryj-printshop/pmwpreviewrenderer.h>
#include <QFont>
#include <QLinearGradient>
namespace avryj_printshop::pmw_detail {
QFont textRenderFont(const PmwTextStyle &, double scaleY);
double textOutlineInset(const PmwTextStyle &, double scaleY);
void paintInsetTextOutline(QPainter &, const QPainterPath &, const QPen &);
double headlineOutlineInset(const PmwSceneObject &);
QFont headlineRenderFont(const PmwSceneObject &);
QPointF headlineDepthDelta(const PmwSceneObject &);
QRectF headlineFaceBounds(const PmwSceneObject &);
QLinearGradient headlineRenderGradient(const PmwSceneObject &);
void paintText(QPainter &, const PmwSceneObject &, const QSizeF &);
void paintGraphic(QPainter &, const PmwSceneObject &);
}
