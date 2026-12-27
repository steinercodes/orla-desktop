#include "duration_text.h"

#include <QLocale>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
QString twoDigits(qint64 number)
{
    return QString::number(number).rightJustified(2, u'0');
}

// Of whole seconds, with the hours only when there are some.
QString clockLike(qint64 seconds)
{
    const qint64 hours = seconds / 3600;
    return (hours > 0 ? QString::number(hours) + u':' : QString()) + twoDigits(seconds / 60 % 60) + u':' +
           twoDigits(seconds % 60);
}

qint64 secondsOf(qint64 duration)
{
    return (qMax<qint64>(0, duration) + 999) / 1000;
}
} // namespace

QString secondsText(qint64 duration)
{
    return clockLike(secondsOf(duration));
}

QString hundredthsText(qint64 duration)
{
    const qint64 time = qMax<qint64>(0, duration);
    return clockLike(time / 1000) + QLocale().decimalPoint() + twoDigits(time / 10 % 100);
}

QString positionText(qint64 position)
{
    const qint64 seconds = qMax<qint64>(0, position) / 1000;
    return seconds < 3600 ? QString::number(seconds / 60) + u':' + twoDigits(seconds % 60) : clockLike(seconds);
}

QString spokenDuration(qint64 duration)
{
    const int all = static_cast<int>(secondsOf(duration));
    QStringList parts;
    if (const int hours = all / 3600; hours > 0) {
        parts.append(DurationText::tr("%n hour(s)", nullptr, hours));
    }
    if (const int minutes = all / 60 % 60; minutes > 0) {
        parts.append(DurationText::tr("%n minute(s)", nullptr, minutes));
    }
    if (const int seconds = all % 60; seconds > 0 || parts.isEmpty()) {
        parts.append(DurationText::tr("%n second(s)", nullptr, seconds));
    }
    const QString last = parts.takeLast();
    return parts.isEmpty() ? last : DurationText::tr("%1 and %2").arg(parts.join(u", "_s), last);
}
} // namespace Orla
