#pragma once

#include <QColor>

#include <memory>
#include <vector>

namespace KDecoration3
{
class DecorationShadow;
}

namespace Orla
{
// The shadows of all frames: costly to draw, and equal for every window. They stay also while no window has them,
// because only one window is the active one: otherwise its shadow would be drawn again, inside of the compositor,
// whenever a person goes from one window to another.
class SharedShadows
{
public:
    [[nodiscard]] std::shared_ptr<KDecoration3::DecorationShadow> get(bool dark, bool active, const QColor &rim,
                                                                      int radius);

private:
    struct Kept {
        bool dark;
        bool active;
        QRgb rim;
        int radius;
        std::shared_ptr<KDecoration3::DecorationShadow> shadow;
    };
    std::vector<Kept> m_kept;
};
} // namespace Orla
