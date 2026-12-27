#pragma once

#include "agenda_item.h"
#include "wall_timer.h"

#include <QDateTime>
#include <QLocale>
#include <QObject>
#include <QtQmlIntegration/qqmlintegration.h>

#include <map>

class QJSEngine;
class QQmlEngine;

namespace Orla
{
class DesktopSettings;
class Events;

// A day of the calendar.
struct CalendarDay {
    Q_GADGET
    QML_VALUE_TYPE(calendarDay)
    Q_PROPERTY(QString id MEMBER id)
    Q_PROPERTY(int number MEMBER number)
    Q_PROPERTY(bool inMonth MEMBER inMonth)
    Q_PROPERTY(bool today MEMBER today)
    Q_PROPERTY(QString color MEMBER color)
    Q_PROPERTY(QString text MEMBER text)

public:
    QString id{}; // As AgendaItem::day.
    int number = 0;
    bool inMonth = false;
    bool today = false;
    QString color{}; // Of its first item, or empty.
    QString text{};  // For screen readers.

    bool operator==(const CalendarDay &) const = default;
};

// The days and what they have: the holidays and the events of the person.
class Agenda : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    // Everything here may change with it. For a binding, it is enough to read it.
    Q_PROPERTY(QString today READ today NOTIFY changed)

public:
    Agenda(Events *events, DesktopSettings *desktop, QObject *parent = nullptr);
    static Agenda *create(QQmlEngine *engine, QJSEngine *);

    [[nodiscard]] QString today() const
    {
        return m_today.toString(Qt::ISODate);
    }

    // The six weeks around a month. "months" counts from the one of today; 0 is Sunday for "firstDay", and 1 Monday.
    Q_INVOKABLE [[nodiscard]] QList<Orla::CalendarDay> month(int months, int firstDay) const;
    // How many weeks a month touches: from four to six.
    Q_INVOKABLE [[nodiscard]] int weeks(int months, int firstDay) const;
    Q_INVOKABLE [[nodiscard]] QString monthName(int months) const;
    Q_INVOKABLE [[nodiscard]] QStringList weekLetters(int firstDay) const;
    Q_INVOKABLE [[nodiscard]] QStringList weekNames(int firstDay) const;
    // How many months this day is from the one of today.
    Q_INVOKABLE [[nodiscard]] int monthsUntil(const QString &day) const;
    Q_INVOKABLE [[nodiscard]] QString daysAfter(const QString &day, int days) const;

    // "Sexta-feira, dezembro", which goes under the number of the day.
    Q_INVOKABLE [[nodiscard]] QString dayHeading(const QString &day) const;
    // "Today", or "sexta-feira, 25 de dezembro".
    Q_INVOKABLE [[nodiscard]] QString dayName(const QString &day) const;
    Q_INVOKABLE [[nodiscard]] QList<Orla::AgendaItem> items(const QString &day) const;
    // "15:00", or "3:00 PM" when the person prefers it so. Empty for the whole day.
    Q_INVOKABLE [[nodiscard]] QString timeOf(const Orla::AgendaItem &item) const;
    // From now on, in the next three months. An event that already began is no more one of them.
    Q_INVOKABLE [[nodiscard]] QList<Orla::AgendaItem> upcoming(int most) const;
    // "Amanhã", "sex., 25 de dez." and the time.
    Q_INVOKABLE [[nodiscard]] QString when(const Orla::AgendaItem &item) const;

    // For the tests: it is this day, and it stays so.
    void setToday(const QDate &today);
    void setNow(const QDateTime &now);

Q_SIGNALS:
    void changed();

private:
    [[nodiscard]] QDateTime now() const;
    void look();
    [[nodiscard]] QDate firstOf(int months) const;
    [[nodiscard]] QList<AgendaItem> itemsOf(const QDate &day) const;

    Events *m_events;
    DesktopSettings *m_desktop;
    QLocale m_locale;
    QDate m_today;
    QDateTime m_fixed; // Instead of the clock of the computer, when it is valid.
    WallTimer m_next;
    mutable std::map<int, QMap<QDate, QString>> m_holidays;
};
} // namespace Orla
