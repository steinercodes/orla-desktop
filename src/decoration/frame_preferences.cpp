#include "frame_preferences.h"

using namespace Qt::StringLiterals;

namespace Orla
{
std::shared_ptr<FramePreferences> FramePreferences::shared()
{
    static std::weak_ptr<FramePreferences> current;
    std::shared_ptr<FramePreferences> preferences = current.lock();
    if (!preferences) {
        preferences = std::make_shared<FramePreferences>(KSharedConfig::openConfig(u"orlarc"_s, KConfig::NoGlobals));
        current = preferences;
    }
    return preferences;
}

FramePreferences::FramePreferences(const KSharedConfig::Ptr &config)
    : m_appearance(config, u"Appearance"_s), m_desktop(config, u"Desktop"_s), m_watcher(KConfigWatcher::create(config))
{
    m_hours.follow(appearance().theme);
    connect(&m_hours, &ThemeHours::changed, this, &FramePreferences::changed);
    connect(m_watcher.data(), &KConfigWatcher::configChanged, this, [this](const KConfigGroup &group) {
        const bool differs = (group.name() == m_appearance.name() && m_appearance.reload()) ||
                             (group.name() == m_desktop.name() && m_desktop.reload());
        if (differs) {
            m_hours.follow(appearance().theme);
            Q_EMIT changed();
        }
    });
}
} // namespace Orla
