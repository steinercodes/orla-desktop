#include "clock.h"

#include "time_zone.h"

#include <QRegularExpression>
#include <QTimeZone>

using namespace Qt::StringLiterals;

namespace Orla
{
QTime timeFrom(const QString &text)
{
    static const QRegularExpression shape(uR"(^(\d{1,2})(?:[:h.]?(\d\d)|h)?(?:min|m)?(am|pm)?$)"_s);
    const auto parts = shape.match(text.toLower().remove(u' '));
    if (!parts.hasMatch()) {
        return {};
    }
    int hour = parts.captured(1).toInt();
    if (const QString half = parts.captured(3); !half.isEmpty()) {
        if (hour < 1 || hour > 12) {
            return {};
        }
        hour = hour % 12 + (half == "pm"_L1 ? 12 : 0);
    }
    return {hour, parts.captured(2).toInt()};
}

QString clockText(QTime time, bool hours24, bool seconds)
{
    const QString format =
        hours24 ? (seconds ? u"HH:mm:ss"_s : u"HH:mm"_s) : (seconds ? u"h:mm:ss AP"_s : u"h:mm AP"_s);
    return QLocale::c().toString(time, format);
}

Clock::Clock(QObject *parent)
    : QObject(parent), m_locale(QLocale::Portuguese, QLocale::Brazil), // The only language of the interface.
      m_now(QDateTime::currentDateTime())
{
    connect(&m_timer, &WallTimer::reached, this, &Clock::refresh);
    connect(&TimeZone::ofThisComputer(), &TimeZone::changed, this, [this] {
        // One of the tests stays where it is.
        if (m_timer.isActive()) {
            refresh();
        }
    });
    wait();
}

void Clock::refresh()
{
    m_now = QDateTime::currentDateTime();
    wait();
    Q_EMIT changed();
}

// Until the next minute or second.
void Clock::wait()
{
    const qint64 now = m_now.toSecsSinceEpoch();
    m_timer.wakeAt(QDateTime::fromSecsSinceEpoch(m_seconds ? now + 1 : now - now % 60 + 60));
}

void Clock::setSeconds(bool seconds)
{
    if (seconds != m_seconds) {
        m_seconds = seconds;
        if (m_timer.isActive()) {
            m_now = QDateTime::currentDateTime();
            wait();
        }
        Q_EMIT changed();
    }
}

void Clock::setNow(const QDateTime &now)
{
    m_timer.stop();
    m_now = now;
    Q_EMIT changed();
}

QString Clock::time() const
{
    return clockText(m_now.time(), m_hours24, m_seconds);
}

QString Clock::text(const QDateTime &moment) const
{
    return clockText(moment.time(), m_hours24);
}

QString Clock::weekday() const
{
    QString name = m_locale.dayName(m_now.date().dayOfWeek());
    name[0] = name.at(0).toUpper();
    return name;
}

QString Clock::dayDate() const
{
    return weekday() + m_locale.toString(m_now.date(), u", d 'de' MMMM"_s);
}

double Clock::secondOfDay() const
{
    const QTime time = m_timer.isActive() ? QTime::currentTime() : m_now.time();
    return time.msecsSinceStartOfDay() / 1000.0;
}

QString Clock::longDate() const
{
    return m_locale.toString(m_now.date(), u"d 'de' MMMM 'de' yyyy"_s);
}

QString Clock::shortDate() const
{
    return m_locale.toString(m_now.date(), u"ddd, d 'de' MMM"_s).remove(u'.');
}

QString Clock::tinyDate() const
{
    return m_now.date().toString(u"dd/MM"_s);
}

QString Clock::fullDate() const
{
    return m_locale.toString(m_now.date(), u"dddd, d 'de' MMMM 'de' yyyy"_s);
}

QString Clock::zone() const
{
    return QString::fromUtf8(QTimeZone::systemTimeZoneId()).replace(u'_', u' ');
}
} // namespace Orla
