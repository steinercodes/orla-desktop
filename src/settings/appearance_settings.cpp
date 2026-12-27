#include "appearance_settings.h"

#include <QLoggingCategory>
#include <QQmlEngine>

using namespace Qt::StringLiterals;

Q_LOGGING_CATEGORY(lcSettings, "orla.settings")

namespace Orla
{
AppearanceSettings::AppearanceSettings(const KSharedConfig::Ptr &config, QObject *parent)
    : QObject(parent), m_stored(config, u"Appearance"_s), m_watcher(KConfigWatcher::create(config))
{
    m_hours.follow(theme());
    connect(&m_hours, &ThemeHours::changed, this, &AppearanceSettings::changed);
    connect(m_watcher.data(), &KConfigWatcher::configChanged, this, [this](const KConfigGroup &group) {
        if (group.name() == m_stored.name()) {
            reload();
        }
    });
}

KSharedConfig::Ptr AppearanceSettings::openConfig()
{
    if (usesDefaultPreferences()) {
        return KSharedConfig::openConfig(QString(), KConfig::SimpleConfig); // Only in memory.
    }
    // NoGlobals: the preferences of KDE, in kdeglobals, are not a source of these.
    return KSharedConfig::openConfig(u"orlarc"_s, KConfig::NoGlobals);
}

AppearanceSettings *AppearanceSettings::create(QQmlEngine *engine, QJSEngine *)
{
    return new AppearanceSettings(openConfig(), engine);
}

void AppearanceSettings::save(const Appearance &next)
{
    if (next == m_stored.values()) {
        return;
    }
    const bool saved = m_stored.save(next);
    reload();
    if (!saved) {
        qCWarning(lcSettings) << "The appearance was not saved";
        Q_EMIT saveFailed();
    }
}

void AppearanceSettings::reload()
{
    if (m_stored.reload()) {
        m_hours.follow(theme());
        Q_EMIT changed();
    }
}
} // namespace Orla
