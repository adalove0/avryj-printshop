#pragma once
#include <avryj-printshop/pmwpreviewrenderer.h>
#include <QFont>
namespace avryj_printshop::pmw_detail {
QFont textRenderFont(const PmwTextStyle &, double scaleY);
QFont headlineRenderFont(const PmwSceneObject &);
void paintText(QPainter &, const PmwSceneObject &, const QSizeF &);
void paintGraphic(QPainter &, const PmwSceneObject &);
}
