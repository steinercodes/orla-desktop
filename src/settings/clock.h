#pragma once

#include "wall_timer.h"

#include <QLocale>
#include <QtQmlIntegration/qqmlintegration.h>

namespace Orla
{
// "09:41", or "9:41 AM".
[[nodiscard]] QString clockText(QTime time, bool hours24, bool seconds = false);
// What a person writes for an hour: "15:00", "7:30", "15h", "15h30", "1530", "3 pm". Not valid for anything else.
[[nodiscard]] QTime timeFrom(const QString &text);

// The time as the design writes it. It wakes up only when the text changes, and at once when the clock of the system is
// set, the computer wakes up or it comes to be in another time zone.
class Clock : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(bool hours24 MEMBER m_hours24 NOTIFY changed)
    // Whether "time" has them.
    Q_PROPERTY(bool seconds READ hasSeconds WRITE setSeconds NOTIFY changed)
    Q_PROPERTY(QString time READ time NOTIFY changed)
    Q_PROPERTY(QString weekday READ weekday NOTIFY changed)
    Q_PROPERTY(QString dayDate READ dayDate NOTIFY changed)
    Q_PROPERTY(QString longDate READ longDate NOTIFY changed)
    Q_PROPERTY(QString shortDate READ shortDate NOTIFY changed)
    Q_PROPERTY(QString tinyDate READ tinyDate NOTIFY changed)
    Q_PROPERTY(QString fullDate READ fullDate NOTIFY changed)
    Q_PROPERTY(QString zone READ zone NOTIFY changed)

public:
    explicit Clock(QObject *parent = nullptr);

    [[nodiscard]] bool hasSeconds() const
    {
        return m_seconds;
    }
    void setSeconds(bool seconds);

    [[nodiscard]] QString time() const;      // "09:41", or "9:41 AM".
    [[nodiscard]] QString weekday() const;   // "Terça-feira".
    [[nodiscard]] QString dayDate() const;   // "Terça-feira, 22 de dezembro".
    [[nodiscard]] QString longDate() const;  // "22 de dezembro de 2026".
    [[nodiscard]] QString shortDate() const; // "ter, 22 de dez".
    [[nodiscard]] QString tinyDate() const;  // "22/12".
    [[nodiscard]] QString fullDate() const;  // "terça-feira, 22 de dezembro de 2026".
    [[nodiscard]] QString zone() const;      // "America/Sao Paulo".

    // Another moment, written in the same way as "time" without seconds.
    Q_INVOKABLE [[nodiscard]] QString text(const QDateTime &moment) const;

    // Since midnight, of this very moment and not of the last second.
    Q_INVOKABLE [[nodiscard]] double secondOfDay() const;

    // For the tests: shows this moment and stops.
    Q_INVOKABLE void setNow(const QDateTime &now);

Q_SIGNALS:
    void changed();

private:
    void refresh();
    void wait();

    QLocale m_locale;
    QDateTime m_now;
    bool m_hours24 = true;
    bool m_seconds = false;
    WallTimer m_timer;
};
} // namespace Orla
