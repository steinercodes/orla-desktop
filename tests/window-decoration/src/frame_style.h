#pragma once

#include <QColor>

namespace orla::proof {

// Light theme of design/orla-kit.css. QML reads the same values from Theme.qml; sharing one source
// between QML and C++ is left for the design system stage.
struct FrameStyle {
    QColor frame;
    QColor edge{255, 255, 255, 128};
    QColor line{16, 45, 52, 28};
    QColor caption;
    QColor symbol{0x3f, 0x56, 0x5b};
    QColor symbolHovered{0x10, 0x27, 0x2c};
    QColor symbolOnDanger{255, 255, 255};
    QColor capsule{16, 55, 64, 14};
    QColor buttonHovered{16, 55, 64, 26};
    QColor danger{0xb5, 0x37, 0x2a};
};

// glass is 0 to 1; 0 also stands for a compositor that cannot blur.
[[nodiscard]] FrameStyle frameStyle(bool active, qreal glass);

} // namespace orla::proof
