#pragma once

#include <QObject>
#include <QtQmlIntegration/qqmlintegration.h>

namespace Orla
{
// Something of a day: a holiday, or an event of the person.
struct AgendaItem {
    Q_GADGET
    QML_VALUE_TYPE(agendaItem)
    Q_PROPERTY(QString id MEMBER id)
    Q_PROPERTY(QString title MEMBER title)
    Q_PROPERTY(QString day MEMBER day)
    Q_PROPERTY(QString time MEMBER time)
    Q_PROPERTY(QString color MEMBER color)
    Q_PROPERTY(bool holiday MEMBER holiday)

public:
    QString id{};
    QString title{};
    QString day{};   // "2026-12-25": QML would give a date another day in some time zones.
    QString time{};  // "15:00", or empty for the whole day.
    QString color{}; // The name of one of the colors of Theme.
    bool holiday = false;

    bool operator==(const AgendaItem &) const = default;
};
} // namespace Orla
