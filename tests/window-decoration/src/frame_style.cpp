#include "frame_style.h"

namespace orla::proof {

FrameStyle frameStyle(bool active, qreal glass)
{
    FrameStyle style;
    if (glass > 0) {
        // --frame with --glass from apply() in design/orla-core.js; inactive windows use .97.
        style.frame = QColor(0xe8, 0xf0, 0xf0);
        style.frame.setAlphaF(static_cast<float>(active ? 1 - glass * .46 : .97));
    } else {
        style.frame = QColor(0xe6, 0xee, 0xee);
    }
    style.caption = active ? QColor(0x10, 0x27, 0x2c) : QColor(0x5a, 0x6f, 0x74);
    return style;
}

} // namespace orla::proof
