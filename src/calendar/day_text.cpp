#include "day_text.h"

#include "clock.h"

#include <QRegularExpression>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
constexpr int firstYear = 1900;
constexpr int lastYear = 2199;
constexpr int thisCentury = 2000;

QDate checked(int year, int month, int day)
{
    if (year < 100) {
        year += thisCentury;
    }
    return year >= firstYear && year <= lastYear ? QDate(year, month, day) : QDate();
}
} // namespace

QDate dayFrom(const QString &text, QDate around)
{
    static const QRegularExpression separated(uR"(^(\d{1,4})[^\d\w]+(\d{1,2})(?:[^\d\w]+(\d{1,4}))?$)"_s);
    static const QRegularExpression together(uR"(^(\d\d)(\d\d)(\d{4}|\d\d)?$)"_s);
    const QString written = text.trimmed();
    if (const auto parts = separated.match(written); parts.hasMatch()) {
        if (parts.capturedLength(1) == 4) {
            return checked(parts.captured(1).toInt(), parts.captured(2).toInt(), parts.captured(3).toInt());
        }
        const QString year = parts.captured(3);
        // A year has two digits or four.
        return year.size() == 1 || year.size() == 3 ? QDate()
                                                    : checked(year.isEmpty() ? around.year() : year.toInt(),
                                                              parts.captured(2).toInt(), parts.captured(1).toInt());
    }
    if (const auto parts = together.match(written); parts.hasMatch()) {
        const QString year = parts.captured(3);
        return checked(year.isEmpty() ? around.year() : year.toInt(), parts.captured(2).toInt(),
                       parts.captured(1).toInt());
    }
    return {};
}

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

QString DayText::readDay(const QString &text, const QString &around)
{
    return dayFrom(text, QDate::fromString(around, Qt::ISODate)).toString(Qt::ISODate);
}

QString DayText::readTime(const QString &text)
{
    return timeFrom(text).toString(u"HH:mm"_s);
}

QString DayText::dayText(const QString &day)
{
    return QDate::fromString(day, Qt::ISODate).toString(u"dd/MM/yyyy"_s);
}

QString DayText::timeText(const QString &time, bool hours24)
{
    const QTime moment = QTime::fromString(time, u"HH:mm"_s);
    return moment.isValid() ? clockText(moment, hours24) : QString();
}

QString DayText::movedTime(const QString &time, int minutes)
{
    const QTime moment = QTime::fromString(time, u"HH:mm"_s);
    return moment.isValid() ? moment.addSecs(minutes * 60).toString(u"HH:mm"_s) : time;
}
} // namespace Orla
