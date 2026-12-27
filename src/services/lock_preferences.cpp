#include "lock_preferences.h"

#include "appearance_settings.h"

#include <QQmlEngine>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
constexpr Range blurRange{0, 30};
constexpr Range minutesRange{0, 240};

const QStringList &clocks()
{
    static const QStringList all{u"center"_s, u"stacked"_s, u"corner"_s, u"hands"_s};
    return all;
}

const QStringList &amounts()
{
    static const QStringList all{u"all"_s, u"app"_s, u"none"_s};
    return all;
}
} // namespace

LockValues LockValues::read(const KConfigGroup &group)
{
    const auto text = [&group](const char *key) { return group.readEntry(key, QString()); };
    const LockValues defaults;
    return {.clock = parseChoice(text("Clock"), clocks()).value_or(defaults.clock),
            .wallpaper = text("Wallpaper"),
            .blur = parseInt(text("Blur"), blurRange).value_or(defaults.blur),
            .notices = parseChoice(text("Notices"), amounts()).value_or(defaults.notices),
            .agenda = parseBool(text("Agenda")).value_or(defaults.agenda),
            .media = parseBool(text("Media")).value_or(defaults.media),
            .minutes = parseInt(text("Minutes"), minutesRange).value_or(defaults.minutes)};
}

Entries LockValues::entries() const
{
    return {{u"Clock"_s, clock},
            {u"Wallpaper"_s, wallpaper},
            {u"Blur"_s, QString::number(blur)},
            {u"Notices"_s, notices},
            {u"Agenda"_s, boolText(agenda)},
            {u"Media"_s, boolText(media)},
            {u"Minutes"_s, QString::number(minutes)}};
}

bool LockValues::isValid() const
{
    return clocks().contains(clock) && amounts().contains(notices) && blurRange.contains(blur) &&
           minutesRange.contains(minutes);
}

LockPreferences::LockPreferences(const KSharedConfig::Ptr &config, QObject *parent)
    : QObject(parent), m_stored(config, u"Lock"_s), m_watcher(KConfigWatcher::create(config))
{
    connect(m_watcher.data(), &KConfigWatcher::configChanged, this, [this](const KConfigGroup &group) {
        if (group.name() == m_stored.name() && m_stored.reload()) {
            Q_EMIT changed();
        }
    });
}

LockPreferences *LockPreferences::create(QQmlEngine *engine, QJSEngine *)
{
    return new LockPreferences(AppearanceSettings::openConfig(), engine);
}

template <typename Value>
void LockPreferences::store(Value LockValues::*member, const Value &value)
{
    LockValues next = m_stored.values();
    next.*member = value;
    if (next == m_stored.values()) {
        return;
    }
    (void)m_stored.save(next);
    (void)m_stored.reload(); // Also when it was not stored, to show what counts.
    Q_EMIT changed();
}

void LockPreferences::setClock(const QString &clock)
{
    store(&LockValues::clock, clock);
}

void LockPreferences::setWallpaper(const QString &wallpaper)
{
    store(&LockValues::wallpaper, wallpaper);
}

void LockPreferences::setBlur(int pixels)
{
    store(&LockValues::blur, pixels);
}

void LockPreferences::setNotices(const QString &notices)
{
    store(&LockValues::notices, notices);
}

void LockPreferences::setAgenda(bool shows)
{
    store(&LockValues::agenda, shows);
}

void LockPreferences::setMedia(bool shows)
{
    store(&LockValues::media, shows);
}

void LockPreferences::setMinutes(int minutes)
{
    store(&LockValues::minutes, minutes);
}
} // namespace Orla
