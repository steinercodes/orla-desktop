#include "shared_appearance.h"

#include "settings_portal.h"

using namespace Qt::StringLiterals;

namespace Orla
{
QVariantMap SharedAppearance::values() const
{
    const AccentColor accent{.red = m_accent.redF(), .green = m_accent.greenF(), .blue = m_accent.blueF()};
    return {
        {u"color-scheme"_s, m_dark ? 1U : 2U},
        {u"accent-color"_s, QVariant::fromValue(accent)},
        {u"contrast"_s, m_highContrast ? 1U : 0U},
        {u"reduced-motion"_s, m_reducedMotion ? 1U : 0U},
    };
}
} // namespace Orla
