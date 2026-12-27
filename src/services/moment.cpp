#include "moment.h"

#include <QDateTime>
#include <QFile>
#include <QStringList>

#include <algorithm>
#include <ctime>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
QString startOfThisComputer()
{
    static const QString id = [] {
        QFile file(u"/proc/sys/kernel/random/boot_id"_s);
        return file.open(QIODevice::ReadOnly) ? QString::fromLatin1(file.readAll().trimmed()) : QString();
    }();
    return id;
}
} // namespace

Moment Moment::now()
{
    timespec running{};
    clock_gettime(CLOCK_BOOTTIME, &running);
    return {.start = startOfThisComputer(),
            .running = qint64(running.tv_sec) * 1000 + running.tv_nsec / 1'000'000,
            .calendar = QDateTime::currentMSecsSinceEpoch()};
}

qint64 Moment::until(const Moment &later) const
{
    const bool isSameStart = !start.isEmpty() && start == later.start;
    return std::max<qint64>(0, isSameStart ? later.running - running : later.calendar - calendar);
}

QString Moment::text() const
{
    return u"%1 %2 %3"_s.arg(start).arg(running).arg(calendar);
}

std::optional<Moment> Moment::parse(const QString &text)
{
    const QStringList parts = text.split(u' ');
    if (parts.size() != 3) {
        return std::nullopt;
    }
    bool isRunning = false;
    bool isCalendar = false;
    const Moment moment{
        .start = parts[0], .running = parts[1].toLongLong(&isRunning), .calendar = parts[2].toLongLong(&isCalendar)};
    const bool isValid = isRunning && isCalendar && moment.running >= 0 && moment.calendar > 0 && parts[0].size() <= 64;
    return isValid ? std::optional(moment) : std::nullopt;
}
} // namespace Orla
