#pragma once
#include <printworks/pmwpreviewrenderer.h>
namespace printworks::pmw_detail {
void paintText(QPainter &, const PmwSceneObject &, const QSizeF &);
void paintGraphic(QPainter &, const PmwSceneObject &);
}
