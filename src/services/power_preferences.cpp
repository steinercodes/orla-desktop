#include "power_preferences.h"

#include "appearance_settings.h"

#include <QQmlEngine>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
constexpr Range screenOffRange{0, 240};
} // namespace

PowerValues PowerValues::read(const KConfigGroup &group)
{
    const auto text = [&group](const char *key) { return group.readEntry(key, QString()); };
    const PowerValues defaults;
    return {.screenOff = parseInt(text("ScreenOff"), screenOffRange).value_or(defaults.screenOff),
            .showPercent = parseBool(text("ShowPercent")).value_or(defaults.showPercent)};
}

Entries PowerValues::entries() const
{
    return {{u"ScreenOff"_s, QString::number(screenOff)}, {u"ShowPercent"_s, boolText(showPercent)}};
}

bool PowerValues::isValid() const
{
    return screenOffRange.contains(screenOff);
}

PowerPreferences::PowerPreferences(const KSharedConfig::Ptr &config, QObject *parent)
    : QObject(parent), m_stored(config, u"Power"_s), m_watcher(KConfigWatcher::create(config))
{
    connect(m_watcher.data(), &KConfigWatcher::configChanged, this, [this](const KConfigGroup &group) {
        if (group.name() == m_stored.name() && m_stored.reload()) {
            Q_EMIT changed();
        }
    });
}

PowerPreferences *PowerPreferences::create(QQmlEngine *engine, QJSEngine *)
{
    return new PowerPreferences(AppearanceSettings::openConfig(), engine);
}

void PowerPreferences::setScreenOff(int minutes)
{
    PowerValues next = m_stored.values();
    next.screenOff = minutes;
    store(next);
}

void PowerPreferences::setShowPercent(bool shows)
{
    PowerValues next = m_stored.values();
    next.showPercent = shows;
    store(next);
}

void PowerPreferences::store(const PowerValues &next)
{
    if (next == m_stored.values()) {
        return;
    }
    (void)m_stored.save(next);
    (void)m_stored.reload(); // Also when it was not stored, to show what counts.
    Q_EMIT changed();
}
} // namespace Orla
