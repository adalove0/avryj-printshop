#pragma once

#include <avryj-printshop/pmwscenereader.h>

#include <QPainter>

namespace avryj_printshop {

class PmwPreviewRenderer
{
public:
    static void paint(
        QPainter &painter,
        const PmwScene &scene,
        bool showBounds = true
    );
};

}
