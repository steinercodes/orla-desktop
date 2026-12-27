#include "agenda.h"

#include "clock.h"
#include "day_text.h"
#include "desktop_settings.h"
#include "events.h"
#include "holidays.h"
#include "time_zone.h"

#include <QQmlEngine>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
constexpr int shownDays = 42;
constexpr int nextDays = 90;   // How far upcoming() looks, as in design/Main.dc.html.
constexpr int farthest = 1200; // Months.

QDate dateOf(const QString &day)
{
    return QDate::fromString(day, Qt::ISODate);
}

QString capital(QString text)
{
    if (!text.isEmpty()) {
        text[0] = text.at(0).toUpper();
    }
    return text;
}

// From 1 for Monday to 7 for Sunday.
int weekday(int firstDay, int place)
{
    return (firstDay + 6 + place) % 7 + 1;
}
} // namespace

Agenda::Agenda(Events *events, DesktopSettings *desktop, QObject *parent)
    : QObject(parent), m_events(events), m_desktop(desktop),
      m_locale(QLocale::Portuguese, QLocale::Brazil), // The only language of the interface.
      m_today(QDate::currentDate())
{
    connect(&m_next, &WallTimer::reached, this, &Agenda::look);
    connect(&TimeZone::ofThisComputer(), &TimeZone::changed, this, &Agenda::look);
    connect(events, &Events::changed, this, &Agenda::look);
    connect(desktop, &DesktopSettings::changed, this, &Agenda::changed);
    look();
}

Agenda *Agenda::create(QQmlEngine *engine, QJSEngine *)
{
    return new Agenda(engine->singletonInstance<Events *>("Orla.Calendar", "Events"),
                      engine->singletonInstance<DesktopSettings *>("Orla.Settings", "Desktop"), engine);
}

QDateTime Agenda::now() const
{
    return m_fixed.isValid() ? m_fixed : QDateTime::currentDateTime();
}

// Until midnight, or until the minute of an event is over and it leaves upcoming().
void Agenda::look()
{
    const QDateTime moment = now();
    m_today = moment.date();
    QDateTime next = m_today.addDays(1).startOfDay();
    const QList<AgendaItem> items = m_events->of(today());
    for (const AgendaItem &item : items) {
        const QDateTime end = QDateTime(m_today, timeFrom(item.time)).addSecs(60);
        if (!item.time.isEmpty() && end > moment) {
            next = std::min(next, end);
        }
    }
    if (!m_fixed.isValid()) {
        m_next.wakeAt(next);
    }
    Q_EMIT changed();
}

void Agenda::setToday(const QDate &today)
{
    setNow(today.startOfDay());
}

void Agenda::setNow(const QDateTime &now)
{
    m_next.stop();
    m_fixed = now;
    look();
}

QDate Agenda::firstOf(int months) const
{
    return QDate(m_today.year(), m_today.month(), 1).addMonths(std::clamp(months, -farthest, farthest));
}

QList<AgendaItem> Agenda::itemsOf(const QDate &day) const
{
    if (!m_holidays.contains(day.year())) {
        m_holidays[day.year()] = holidays(day.year());
    }
    const QString date = day.toString(Qt::ISODate);
    QList<AgendaItem> items = m_events->of(date);
    if (const QString name = m_holidays[day.year()].value(day); !name.isEmpty()) {
        items.prepend({.id = u'h' + date, .title = name, .day = date, .color = u"sol"_s, .holiday = true});
    }
    return items;
}

QList<CalendarDay> Agenda::month(int months, int firstDay) const
{
    const QDate first = firstOf(months);
    const QDate start = first.addDays(-((first.dayOfWeek() - weekday(firstDay, 0) + 7) % 7));
    QList<CalendarDay> days;
    days.reserve(shownDays);
    for (int i = 0; i < shownDays; ++i) {
        const QDate day = start.addDays(i);
        const QList<AgendaItem> here = itemsOf(day);
        QString text = m_locale.toString(day, u"dddd, d 'de' MMMM"_s);
        for (const AgendaItem &item : here) {
            text += u", "_s + item.title;
        }
        days.append({.id = day.toString(Qt::ISODate),
                     .number = day.day(),
                     .inMonth = day.month() == first.month(),
                     .today = day == m_today,
                     .color = here.isEmpty() ? QString() : here.first().color,
                     .text = text});
    }
    return days;
}

int Agenda::weeks(int months, int firstDay) const
{
    const QDate first = firstOf(months);
    return ((first.dayOfWeek() - weekday(firstDay, 0) + 7) % 7 + first.daysInMonth() + 6) / 7;
}

QString Agenda::monthName(int months) const
{
    return capital(m_locale.toString(firstOf(months), u"MMMM 'de' yyyy"_s));
}

QStringList Agenda::weekLetters(int firstDay) const
{
    QStringList letters;
    for (int i = 0; i < 7; ++i) {
        letters.append(m_locale.standaloneDayName(weekday(firstDay, i), QLocale::NarrowFormat).toUpper());
    }
    return letters;
}

QStringList Agenda::weekNames(int firstDay) const
{
    QStringList names;
    for (int i = 0; i < 7; ++i) {
        names.append(m_locale.standaloneDayName(weekday(firstDay, i)));
    }
    return names;
}

int Agenda::monthsUntil(const QString &day) const
{
    const QDate date = dateOf(day);
    return date.isValid() ? (date.year() - m_today.year()) * 12 + date.month() - m_today.month() : 0;
}

QString Agenda::daysAfter(const QString &day, int days) const
{
    return dateOf(day).addDays(days).toString(Qt::ISODate);
}

QString Agenda::dayHeading(const QString &day) const
{
    return capital(m_locale.toString(dateOf(day), u"dddd, MMMM"_s));
}

QString Agenda::dayName(const QString &day) const
{
    const QDate date = dateOf(day);
    return date == m_today ? tr("Today") : m_locale.toString(date, u"dddd, d 'de' MMMM"_s);
}

QList<AgendaItem> Agenda::items(const QString &day) const
{
    const QDate date = dateOf(day);
    return date.isValid() ? itemsOf(date) : QList<AgendaItem>();
}

QList<AgendaItem> Agenda::upcoming(int most) const
{
    const QString time = now().time().toString(u"HH:mm"_s);
    QList<AgendaItem> next = itemsOf(m_today);
    next.removeIf([&time](const AgendaItem &item) { return !item.time.isEmpty() && item.time < time; });
    for (int i = 1; i < nextDays && next.size() < most; ++i) {
        next.append(itemsOf(m_today.addDays(i)));
    }
    return next.first(std::min<qsizetype>(next.size(), most));
}

QString Agenda::timeOf(const AgendaItem &item) const
{
    return DayText::timeText(item.time, m_desktop->hours24());
}

QString Agenda::when(const AgendaItem &item) const
{
    const QDate date = dateOf(item.day);
    const QString day = date == m_today              ? tr("Today")
                        : date == m_today.addDays(1) ? tr("Tomorrow")
                                                     : m_locale.toString(date, u"ddd, d 'de' MMM"_s);
    return item.time.isEmpty() ? day : tr("%1, %2").arg(day, timeOf(item));
}
} // namespace Orla
