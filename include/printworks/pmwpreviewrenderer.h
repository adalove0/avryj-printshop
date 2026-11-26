#pragma once

#include <printworks/pmwscenereader.h>

#include <QPainter>

namespace printworks {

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
