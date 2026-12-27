#include "shared_shadows.h"

#include "frame_shadow.h"

#include <KDecoration3/DecorationShadow>

#include <algorithm>

using KDecoration3::DecorationShadow;

namespace Orla
{
std::shared_ptr<DecorationShadow> SharedShadows::get(bool dark, bool active, const QColor &rim, int radius)
{
    // Those of an earlier appearance only stay with the windows that still have them.
    std::erase_if(m_kept, [&](const Kept &one) {
        return one.dark != dark || one.radius != radius || (one.active == active && one.rim != rim.rgba());
    });
    const auto found = std::ranges::find(m_kept, active, &Kept::active);
    if (found != m_kept.cend()) {
        return found->shadow;
    }
    const FrameShadow source = frameShadow(shadowLayers(dark, active), rim, radius);
    auto shadow = std::make_shared<DecorationShadow>();
    shadow->setShadow(source.image);
    shadow->setInnerShadowRect(source.stretchable);
    shadow->setPadding(source.padding);
    m_kept.push_back({dark, active, rim.rgba(), radius, shadow});
    return shadow;
}
} // namespace Orla
