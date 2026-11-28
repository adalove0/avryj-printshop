#pragma once
#include <avryj-printshop/pmwpreviewrenderer.h>
namespace avryj_printshop::pmw_detail {
void paintText(QPainter &, const PmwSceneObject &, const QSizeF &);
void paintGraphic(QPainter &, const PmwSceneObject &);
}
