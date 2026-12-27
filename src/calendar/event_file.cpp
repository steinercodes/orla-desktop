#include "event_file.h"

#include <QDateTime>
#include <QTimeZone>
#include <QUuid>

#include <libical/ical.h>

#include <algorithm>
#include <array>
#include <mutex>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
constexpr auto colorName = "X-ORLA-COLOR";
constexpr std::array colors{"mare"_L1, "coral"_L1, "sol"_L1, "mata"_L1, "ceu"_L1, "ameixa"_L1};

struct Memory {
    void operator()(char *text) const
    {
        icalmemory_free_buffer(text);
    }
};

QByteArray textOf(const icalcomponent *component)
{
    const std::unique_ptr<char, Memory> text(icalcomponent_as_ical_string_r(component));
    return {text.get()};
}

// The events that Orla shows: those with a day and a name of their own that do not repeat.
bool isShown(icalcomponent *event)
{
    return icalcomponent_get_uid(event) && icalcomponent_get_first_property(event, ICAL_DTSTART_PROPERTY) &&
           !icalcomponent_get_first_property(event, ICAL_RRULE_PROPERTY) &&
           !icalcomponent_get_first_property(event, ICAL_RDATE_PROPERTY) &&
           !icalcomponent_get_first_property(event, ICAL_RECURRENCEID_PROPERTY);
}

icalproperty *colorOf(icalcomponent *event)
{
    for (icalproperty *one = icalcomponent_get_first_property(event, ICAL_X_PROPERTY); one;
         one = icalcomponent_get_next_property(event, ICAL_X_PROPERTY)) {
        if (qstrcmp(icalproperty_get_x_name(one), colorName) == 0) {
            return one;
        }
    }
    return nullptr;
}

QDateTime inThisComputer(const icaltimetype &time, icalproperty *property, icalcomponent *calendar)
{
    const QDate day(time.year, time.month, time.day);
    const QTime hour(time.hour, time.minute, std::min(time.second, 59));
    if (icaltime_is_utc(time)) {
        return QDateTime(day, hour, QTimeZone::UTC).toLocalTime();
    }
    const icalparameter *name = icalproperty_get_first_parameter(property, ICAL_TZID_PARAMETER);
    if (!name) {
        return {day, hour};
    }
    const char *id = icalparameter_get_tzid(name);
    if (const QTimeZone zone{QByteArray(id)}; zone.isValid()) {
        return QDateTime(day, hour, zone).toLocalTime();
    }
    // One that the file itself describes.
    if (icaltimezone *zone = icalcomponent_get_timezone(calendar, id)) {
        return QDateTime::fromSecsSinceEpoch(icaltime_as_timet_with_zone(time, zone));
    }
    return {day, hour};
}

std::optional<AgendaItem> itemOf(icalcomponent *event, icalcomponent *calendar)
{
    icalproperty *start = icalcomponent_get_first_property(event, ICAL_DTSTART_PROPERTY);
    const icaltimetype time = icalproperty_get_dtstart(start);
    if (icaltime_is_null_time(time) || !QDate::isValid(time.year, time.month, time.day)) {
        return {};
    }
    const QDateTime moment = inThisComputer(time, start, calendar);
    icalproperty *color = colorOf(event);
    const QString called = color ? QString::fromUtf8(icalproperty_get_x(color)) : QString();
    return AgendaItem{
        .id = QString::fromUtf8(icalcomponent_get_uid(event)),
        .title = QString::fromUtf8(icalcomponent_get_summary(event)).simplified().left(EventFile::longestTitle),
        .day = moment.date().toString(Qt::ISODate),
        .time = time.is_date ? QString() : moment.time().toString(u"HH:mm"_s),
        .color = std::ranges::contains(colors, called) ? called : colors.front(),
    };
}

icaltimetype timeOf(const AgendaItem &item)
{
    const QDate day = QDate::fromString(item.day, Qt::ISODate);
    icaltimetype time = icaltime_null_time();
    time.year = day.year();
    time.month = day.month();
    time.day = day.day();
    time.is_date = item.time.isEmpty() ? 1 : 0;
    if (!item.time.isEmpty()) {
        const QTime hour = QTime::fromString(item.time, u"HH:mm"_s);
        time.hour = hour.hour();
        time.minute = hour.minute();
    }
    return time;
}

// How long an event of another program takes stays the same.
void setStart(icalcomponent *event, const AgendaItem &item)
{
    const bool lasted = icalcomponent_get_first_property(event, ICAL_DTEND_PROPERTY) ||
                        icalcomponent_get_first_property(event, ICAL_DURATION_PROPERTY);
    const icaldurationtype length = lasted ? icalcomponent_get_duration(event) : icaldurationtype_null_duration();
    icalcomponent_remove_property_by_kind(event, ICAL_DTSTART_PROPERTY);
    icalcomponent_remove_property_by_kind(event, ICAL_DTEND_PROPERTY);
    icalcomponent_remove_property_by_kind(event, ICAL_DURATION_PROPERTY);
    icalcomponent_add_property(event, icalproperty_new_dtstart(timeOf(item)));
    if (lasted && !icaldurationtype_is_null_duration(length)) {
        icalcomponent_add_property(event, icalproperty_new_duration(length));
    }
}

void setColor(icalcomponent *event, const QString &color)
{
    if (icalproperty *before = colorOf(event)) {
        icalcomponent_remove_property(event, before);
        icalproperty_free(before);
    }
    icalproperty *property = icalproperty_new_x(color.toUtf8().constData());
    icalproperty_set_x_name(property, colorName);
    icalcomponent_add_property(event, property);
}

// When the event was changed, as the standard asks for.
void stamp(icalcomponent *event)
{
    const icaltimetype now = icaltime_current_time_with_zone(icaltimezone_get_utc_timezone());
    icalcomponent_remove_property_by_kind(event, ICAL_DTSTAMP_PROPERTY);
    icalcomponent_remove_property_by_kind(event, ICAL_LASTMODIFIED_PROPERTY);
    icalcomponent_add_property(event, icalproperty_new_dtstamp(now));
    icalcomponent_add_property(event, icalproperty_new_lastmodified(now));
}
} // namespace

void EventFile::Release::operator()(icalcomponent *component) const
{
    icalcomponent_free(component);
}

EventFile::EventFile(const QByteArray &text)
{
    static std::once_flag once;
    // A wrong file is no reason to end the program.
    std::call_once(once, [] { icalerror_set_errors_are_fatal(false); });

    const QByteArray content = text.trimmed();
    if (!content.isEmpty()) {
        m_calendar.reset(icalparser_parse_string(content.constData()));
        // The library closes by itself what a file that was cut leaves open.
        m_damaged = !m_calendar || icalcomponent_isa(m_calendar.get()) != ICAL_VCALENDAR_COMPONENT ||
                    icalcomponent_count_errors(m_calendar.get()) > 0 || !content.toUpper().endsWith("END:VCALENDAR") ||
                    content.contains('\0');
        if (m_calendar && icalcomponent_isa(m_calendar.get()) == ICAL_VCALENDAR_COMPONENT) {
            icalcomponent_strip_errors(m_calendar.get());
            return;
        }
    }
    m_calendar.reset(icalcomponent_new(ICAL_VCALENDAR_COMPONENT));
    icalcomponent_add_property(m_calendar.get(), icalproperty_new_version("2.0"));
    icalcomponent_add_property(m_calendar.get(), icalproperty_new_prodid("-//Orla//Calendar//PT"));
}

EventFile::~EventFile() = default;
EventFile::EventFile(EventFile &&) noexcept = default;
EventFile &EventFile::operator=(EventFile &&) noexcept = default;

QByteArray EventFile::text() const
{
    return textOf(m_calendar.get());
}

QList<AgendaItem> EventFile::events() const
{
    QList<AgendaItem> all;
    for (icalcomponent *event = icalcomponent_get_first_component(m_calendar.get(), ICAL_VEVENT_COMPONENT); event;
         event = icalcomponent_get_next_component(m_calendar.get(), ICAL_VEVENT_COMPONENT)) {
        if (isShown(event)) {
            if (const auto item = itemOf(event, m_calendar.get())) {
                all.append(*item);
            }
        }
    }
    return all;
}

icalcomponent *EventFile::find(const QString &id) const
{
    const QByteArray wanted = id.toUtf8();
    for (icalcomponent *event = icalcomponent_get_first_component(m_calendar.get(), ICAL_VEVENT_COMPONENT); event;
         event = icalcomponent_get_next_component(m_calendar.get(), ICAL_VEVENT_COMPONENT)) {
        if (isShown(event) && wanted == icalcomponent_get_uid(event)) {
            return event;
        }
    }
    return nullptr;
}

QByteArray EventFile::event(const QString &id) const
{
    const icalcomponent *found = find(id);
    return found ? textOf(found) : QByteArray();
}

QString EventFile::add(const AgendaItem &item)
{
    const QString id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    icalcomponent *event = icalcomponent_new(ICAL_VEVENT_COMPONENT);
    icalcomponent_set_uid(event, id.toUtf8().constData());
    icalcomponent_set_summary(event, item.title.toUtf8().constData());
    setStart(event, item);
    setColor(event, item.color);
    stamp(event);
    icalcomponent_add_component(m_calendar.get(), event);
    return id;
}

bool EventFile::change(const AgendaItem &item)
{
    icalcomponent *event = find(item.id);
    const auto before = event ? itemOf(event, m_calendar.get()) : std::nullopt;
    if (!before) {
        return false;
    }
    if (before->title != item.title) {
        icalcomponent_set_summary(event, item.title.toUtf8().constData());
    }
    if (before->day != item.day || before->time != item.time) {
        setStart(event, item);
    }
    if (before->color != item.color) {
        setColor(event, item.color);
    }
    stamp(event);
    return true;
}

bool EventFile::remove(const QString &id)
{
    icalcomponent *event = find(id);
    if (!event) {
        return false;
    }
    icalcomponent_remove_component(m_calendar.get(), event);
    icalcomponent_free(event);
    return true;
}

bool EventFile::put(const QString &id, const QByteArray &event)
{
    remove(id);
    if (event.isEmpty()) {
        return true;
    }
    icalcomponent *component = icalcomponent_new_from_string(event.constData());
    if (!component) {
        return false;
    }
    icalcomponent_add_component(m_calendar.get(), component);
    return true;
}
} // namespace Orla
