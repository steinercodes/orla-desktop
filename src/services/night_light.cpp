#include "night_light.h"

#include "appearance_settings.h"
#include "clock.h"
#include "compositor_config.h"
#include "time_zone.h"

#include <QLoggingCategory>
#include <QQmlEngine>

using namespace Qt::StringLiterals;

Q_LOGGING_CATEGORY(lcLight, "orla.light")

namespace Orla
{
namespace
{
constexpr Range warmthRange{10, 100};

std::optional<QTime> parseTime(const QString &text)
{
    const QTime time = QTime::fromString(text, u"HH:mm"_s);
    return time.isValid() ? std::optional(time) : std::nullopt;
}

QString timeText(QTime time)
{
    return time.toString(u"HH:mm"_s);
}
} // namespace

bool NightPreferences::covers(QTime time) const
{
    return from <= to ? time >= from && time < to : time >= from || time < to;
}

QDateTime NightPreferences::nextChange(const QDateTime &moment) const
{
    if (now || !scheduled || from == to) {
        return {};
    }
    const auto next = [&moment](QTime time) {
        const QDateTime today(moment.date(), time);
        return today > moment ? today : QDateTime(moment.date().addDays(1), time);
    };
    return std::min(next(from), next(to));
}

NightPreferences NightPreferences::read(const KConfigGroup &group)
{
    const auto text = [&group](const char *key) { return group.readEntry(key, QString()); };
    const NightPreferences defaults;
    return {.now = parseBool(text("Now")).value_or(defaults.now),
            .scheduled = parseBool(text("Scheduled")).value_or(defaults.scheduled),
            .from = parseTime(text("From")).value_or(defaults.from),
            .to = parseTime(text("To")).value_or(defaults.to),
            .warmth = parseInt(text("Warmth"), warmthRange).value_or(defaults.warmth)};
}

Entries NightPreferences::entries() const
{
    return {
        {u"Now"_s, boolText(now)}, {u"Scheduled"_s, boolText(scheduled)},  {u"From"_s, timeText(from)},
        {u"To"_s, timeText(to)},   {u"Warmth"_s, QString::number(warmth)},
    };
}

bool NightPreferences::isValid() const
{
    return from.isValid() && to.isValid() && warmthRange.contains(warmth);
}

NightLight::NightLight(const KSharedConfig::Ptr &config, QObject *parent, std::function<QDateTime()> clock)
    : QObject(parent), m_clock(std::move(clock)), m_preferences(config, u"NightLight"_s),
      m_watcher(KConfigWatcher::create(config))
{
    connect(&m_timer, &WallTimer::reached, this, &NightLight::look);
    connect(&TimeZone::ofThisComputer(), &TimeZone::changed, this, &NightLight::look);
    connect(m_watcher.data(), &KConfigWatcher::configChanged, this, [this](const KConfigGroup &group) {
        if (group.name() == m_preferences.name() && m_preferences.reload()) {
            look();
            Q_EMIT changed();
        }
    });
    look();
}

NightLight *NightLight::create(QQmlEngine *engine, QJSEngine *)
{
    return new NightLight(AppearanceSettings::openConfig(), engine);
}

QString NightLight::from() const
{
    return timeText(m_preferences.values().from);
}

QString NightLight::to() const
{
    return timeText(m_preferences.values().to);
}

void NightLight::setNow(bool now)
{
    NightPreferences next = m_preferences.values();
    next.now = now;
    save(next);
}

void NightLight::setScheduled(bool scheduled)
{
    NightPreferences next = m_preferences.values();
    next.scheduled = scheduled;
    save(next);
}

void NightLight::setFrom(const QString &text)
{
    NightPreferences next = m_preferences.values();
    if (const QTime time = timeFrom(text); time.isValid()) {
        next.from = time;
    }
    save(next);
}

void NightLight::setTo(const QString &text)
{
    NightPreferences next = m_preferences.values();
    if (const QTime time = timeFrom(text); time.isValid()) {
        next.to = time;
    }
    save(next);
}

void NightLight::setWarmth(int warmth)
{
    NightPreferences next = m_preferences.values();
    next.warmth = warmth;
    save(next);
}

void NightLight::toggle()
{
    NightPreferences next = m_preferences.values();
    next.now = !m_active;
    next.scheduled = next.scheduled && !m_active;
    save(next);
}

void NightLight::look()
{
    const QDateTime moment = m_clock();
    const bool active = m_preferences.values().isActive(moment.time());
    if (const QDateTime next = m_preferences.values().nextChange(moment); next.isValid()) {
        m_timer.wakeAt(next);
    } else {
        m_timer.stop();
    }
    if (std::exchange(m_active, active) != active) {
        Q_EMIT changed();
    }
}

void NightLight::save(const NightPreferences &next)
{
    if (next == m_preferences.values()) {
        return;
    }
    const bool saved = m_preferences.save(next);
    if (m_preferences.reload() || saved) {
        look();
        Q_EMIT changed();
    }
    if (!saved) {
        qCWarning(lcLight) << "The night light was not saved";
        Q_EMIT saveFailed();
    }
}

NightLightKeeper::NightLightKeeper(QObject *parent) : QObject(parent)
{
    connect(this, &NightLightKeeper::changed, this, &NightLightKeeper::write);
    // Also when nothing changes: the session before may have ended at night, and KWin would go on with it.
    QMetaObject::invokeMethod(this, &NightLightKeeper::write, Qt::QueuedConnection);
}

void NightLightKeeper::write() const
{
    const QString file = u"kwinrc"_s;
    const KSharedConfig::Ptr config = openCompositorConfig(file);
    KConfigGroup group = config->group(u"NightColor"_s);
    QStringList changes;
    const auto store = [&group, &changes](const QString &key, const auto &value) {
        if (group.readEntry(key, QString()) != QVariant(value).toString()) {
            group.writeEntry(key, value);
            changes.append(key);
        }
    };
    // KWin only has to know the temperature of now.
    store(u"Mode"_s, u"Constant"_s);
    store(u"NightTemperature"_s, m_temperature);
    store(u"Active"_s, m_active);
    if (changes.isEmpty()) {
        return;
    }
    if (!config->syncNow()) {
        qCWarning(lcLight) << "The night light did not reach the compositor";
        return;
    }
    tellCompositor(file, group.name(), changes);
}
} // namespace Orla
