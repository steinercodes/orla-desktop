#include "world_clock.h"

#include "app_search.h"
#include "appearance_settings.h"
#include "city_names.h"

#include <QTimeZone>

#include <algorithm>
#include <array>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
// The menu of design/Relogio.dc.html.
const QStringList &usualZones()
{
    static const QStringList zones{u"America/Noronha"_s,
                                   u"America/Manaus"_s,
                                   u"America/Rio_Branco"_s,
                                   u"America/Sao_Paulo"_s,
                                   u"America/Argentina/Buenos_Aires"_s,
                                   u"America/New_York"_s,
                                   u"America/Los_Angeles"_s,
                                   u"Europe/Lisbon"_s,
                                   u"Europe/London"_s,
                                   u"Europe/Paris"_s,
                                   u"Africa/Luanda"_s,
                                   u"Asia/Dubai"_s,
                                   u"Asia/Tokyo"_s,
                                   u"Australia/Sydney"_s};
    return zones;
}
} // namespace

QString differenceText(const QDateTime &here, const QDateTime &there)
{
    const int minutes = (there.offsetFromUtc() - here.offsetFromUtc()) / 60;
    if (minutes == 0) {
        return WorldClock::tr("Same time");
    }
    const int length = std::abs(minutes);
    QString text = minutes > 0 ? u"+"_s : u"−"_s;
    if (length >= 60) {
        text += WorldClock::tr("%1 h").arg(length / 60);
    }
    if (length % 60 != 0) {
        // "8 h 45", but "30 min".
        text += length >= 60 ? u' ' + QString::number(length % 60) : WorldClock::tr("%1 min").arg(length);
    }
    if (there.date() != here.date()) {
        text =
            (there.date() > here.date() ? WorldClock::tr("%1, tomorrow") : WorldClock::tr("%1, yesterday")).arg(text);
    }
    return text;
}

ClockValues ClockValues::read(const KConfigGroup &group)
{
    if (!group.hasKey("Cities")) {
        return {};
    }
    ClockValues values{.cities = {}};
    const QStringList stored = group.readEntry("Cities", QString()).split(u' ', Qt::SkipEmptyParts);
    for (const QString &zone : stored) {
        if (!values.cities.contains(zone) && values.cities.size() < mostCities && !namedZone(zone).id.isEmpty()) {
            values.cities.append(zone);
        }
    }
    return values;
}

Entries ClockValues::entries() const
{
    return {{u"Cities"_s, cities.join(u' ')}};
}

bool ClockValues::isValid() const
{
    return cities.size() <= mostCities &&
           std::ranges::none_of(cities, [](const QString &zone) { return namedZone(zone).id.isEmpty(); });
}

WorldClock::WorldClock(QObject *parent)
    : QObject(parent), m_config(AppearanceSettings::openConfig()), m_stored(m_config, u"Clock"_s),
      m_watcher(KConfigWatcher::create(m_config)), m_desktop(m_config), m_now(QDateTime::currentDateTime())
{
    connect(m_watcher.data(), &KConfigWatcher::configChanged, this, [this](const KConfigGroup &group) {
        if (group.name() == m_stored.name() && m_stored.reload()) {
            look();
        }
    });
    connect(&m_desktop, &DesktopSettings::changed, this, &WorldClock::look);
    connect(&m_clock, &Clock::changed, this, [this] {
        if (!m_stopped) {
            m_now = QDateTime::currentDateTime();
            look();
        }
    });
    look();
}

void WorldClock::setNow(const QDateTime &now)
{
    m_stopped = true;
    m_now = now;
    look();
}

City WorldClock::describe(const QString &zone) const
{
    const NamedZone named = namedZone(zone);
    const QDateTime there = m_now.toTimeZone(QTimeZone(zone.toLatin1()));
    return {.id = zone,
            .name = named.city,
            .country = named.country,
            .time = clockText(there.time(), m_desktop.hours24()),
            .difference = differenceText(m_now, there)};
}

void WorldClock::look()
{
    QList<City> cities;
    for (const QString &zone : m_stored.values().cities) {
        cities.append(describe(zone));
    }
    if (cities != m_cities.items()) {
        m_cities.setItems(cities);
        Q_EMIT changed();
    }
}

QList<City> WorldClock::offered() const
{
    QList<City> cities;
    for (const QString &zone : usualZones()) {
        if (!m_stored.values().cities.contains(zone)) {
            cities.append(describe(zone));
        }
    }
    return cities;
}

QList<City> WorldClock::found(const QString &text) const
{
    const QString wanted = folded(text.trimmed());
    std::array<QList<City>, 3> ranks;
    for (const NamedZone &zone : namedZones()) {
        if (m_stored.values().cities.contains(zone.id)) {
            continue;
        }
        const QString city = folded(zone.city);
        const QString country = folded(zone.country);
        if (city.startsWith(wanted)) {
            ranks[0].append(describe(zone.id));
        } else if (country.startsWith(wanted)) {
            ranks[1].append(describe(zone.id));
        } else if (city.contains(wanted) || country.contains(wanted)) {
            ranks[2].append(describe(zone.id));
        }
    }
    return ranks[0] + ranks[1] + ranks[2];
}

void WorldClock::add(const QString &zone)
{
    if (!m_stored.values().cities.contains(zone)) {
        change(m_stored.values().cities + QStringList{zone});
    }
}

void WorldClock::remove(const QString &zone)
{
    QStringList cities = m_stored.values().cities;
    cities.removeAll(zone);
    change(cities);
}

void WorldClock::change(const QStringList &cities)
{
    if (cities == m_stored.values().cities) {
        return;
    }
    const bool isSaved = m_stored.save({.cities = cities});
    (void)m_stored.reload(); // What is stored is what counts.
    look();
    if (!isSaved) {
        Q_EMIT saveFailed();
    }
}
} // namespace Orla
