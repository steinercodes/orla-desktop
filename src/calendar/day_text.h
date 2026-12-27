#pragma once

#include <QDate>
#include <QObject>
#include <QTime>
#include <QtQmlIntegration/qqmlintegration.h>

namespace Orla
{
// What a person writes for a day, in the order of Brazil: "24/12/2026", "24/12", "24-12-26", "24122026". Without a year
// it is the one of "around". An invalid day for anything else.
[[nodiscard]] QDate dayFrom(const QString &text, QDate around);
// "15:00", "15h", "15h30", "1530", "3 pm".
[[nodiscard]] QTime timeFrom(const QString &text);

// The fields of a day and of an hour. Between them and the rest go "2026-12-24" and "15:00", as in AgendaItem.
class DayText : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    // Both are empty for a text that is neither.
    Q_INVOKABLE [[nodiscard]] static QString readDay(const QString &text, const QString &around);
    Q_INVOKABLE [[nodiscard]] static QString readTime(const QString &text);
    Q_INVOKABLE [[nodiscard]] static QString dayText(const QString &day);
    Q_INVOKABLE [[nodiscard]] static QString timeText(const QString &time, bool hours24);
    // Around midnight. Nothing changes a text that is not a time.
    Q_INVOKABLE [[nodiscard]] static QString movedTime(const QString &time, int minutes);
};
} // namespace Orla
