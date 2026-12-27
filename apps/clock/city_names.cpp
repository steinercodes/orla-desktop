#include "city_names.h"

#include <QCollator>
#include <QTimeZone>

#include <algorithm>
#include <memory>

#include <unicode/locid.h>
#include <unicode/strenum.h>
#include <unicode/timezone.h>
#include <unicode/tznames.h>

namespace Orla
{
namespace
{
const icu::Locale &language()
{
    static const icu::Locale locale("pt", "BR"); // The only language of the interface.
    return locale;
}

QString text(const icu::UnicodeString &from)
{
    return QString::fromUtf16(from.getBuffer(), from.length());
}

// The data of Qt has these names only in English.
QList<NamedZone> readZones()
{
    UErrorCode status = U_ZERO_ERROR;
    const std::unique_ptr<icu::TimeZoneNames> names(icu::TimeZoneNames::createInstance(language(), status));
    const std::unique_ptr<icu::StringEnumeration> all(
        icu::TimeZone::createTimeZoneIDEnumeration(UCAL_ZONE_TYPE_CANONICAL_LOCATION, nullptr, nullptr, status));
    QList<NamedZone> zones;
    while (U_SUCCESS(status)) {
        const icu::UnicodeString *zone = all->snext(status);
        if (!zone) {
            break;
        }
        icu::UnicodeString current;
        icu::UnicodeString city;
        UErrorCode one = U_ZERO_ERROR;
        icu::TimeZone::getIanaID(*zone, current, one);
        names->getExemplarLocationName(*zone, city);
        char region[8]{};
        icu::TimeZone::getRegion(*zone, region, sizeof region, one);
        // The system may have older data than this library, or the other way round.
        if (U_FAILURE(one) || city.isEmpty() || !QTimeZone::isTimeZoneIdAvailable(text(current).toLatin1())) {
            continue;
        }
        icu::UnicodeString country;
        icu::Locale("und", region).getDisplayCountry(language(), country);
        zones.append({.id = text(current), .city = text(city), .country = text(country)});
    }
    const QCollator order(QLocale(QLocale::Portuguese, QLocale::Brazil));
    std::ranges::sort(zones, [&order](const NamedZone &first, const NamedZone &second) {
        return order.compare(first.city, second.city) < 0;
    });
    return zones;
}
} // namespace

const QList<NamedZone> &namedZones()
{
    static const QList<NamedZone> zones = readZones();
    return zones;
}

NamedZone namedZone(const QString &id)
{
    const auto &zones = namedZones();
    const auto found = std::ranges::find(zones, id, &NamedZone::id);
    return found == zones.cend() ? NamedZone() : *found;
}
} // namespace Orla
