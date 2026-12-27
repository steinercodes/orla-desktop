#pragma once

#include "stored_values.h"
#include "wall_timer.h"

#include <QObject>
#include <QTime>
#include <QtQmlIntegration/qqmlintegration.h>

#include <functional>

class QJSEngine;
class QQmlEngine;

namespace Orla
{
// With the defaults of dados/padroes.json.
struct NightPreferences {
    bool now = false;
    bool scheduled = false;
    QTime from{18, 0};
    QTime to{6, 0};
    int warmth = 45; // 10 to 100 percent.

    // Between the two hours, also when midnight is between them.
    [[nodiscard]] bool covers(QTime time) const;
    [[nodiscard]] bool isActive(QTime time) const
    {
        return now || (scheduled && covers(time));
    }
    // The next time that the schedule changes something, after "moment".
    [[nodiscard]] QDateTime nextChange(const QDateTime &moment) const;
    // In kelvin. The default warmth is the temperature that KWin itself proposes.
    [[nodiscard]] int temperature() const
    {
        return 6500 - 45 * warmth;
    }
    bool operator==(const NightPreferences &) const = default;

    // Every value that is missing or not valid becomes the default one, on its own.
    [[nodiscard]] static NightPreferences read(const KConfigGroup &group);
    [[nodiscard]] Entries entries() const;
    [[nodiscard]] bool isValid() const;
};

// The warm colors for the night. KWin draws them; Orla decides when, because the hours of KWin need a service of
// Plasma.
class NightLight : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(bool active READ isActive NOTIFY changed)
    Q_PROPERTY(bool now READ isNow WRITE setNow NOTIFY changed)
    Q_PROPERTY(bool scheduled READ isScheduled WRITE setScheduled NOTIFY changed)
    // As "18:00". A text that is no time changes nothing.
    Q_PROPERTY(QString from READ from WRITE setFrom NOTIFY changed)
    Q_PROPERTY(QString to READ to WRITE setTo NOTIFY changed)
    Q_PROPERTY(int warmth READ warmth WRITE setWarmth NOTIFY changed)
    Q_PROPERTY(int temperature READ temperature NOTIFY changed)

public:
    // The tests give another clock.
    explicit NightLight(
        const KSharedConfig::Ptr &config, QObject *parent = nullptr,
        std::function<QDateTime()> clock = [] { return QDateTime::currentDateTime(); });
    static NightLight *create(QQmlEngine *engine, QJSEngine *);

    [[nodiscard]] bool isActive() const
    {
        return m_active;
    }
    [[nodiscard]] bool isNow() const
    {
        return m_preferences.values().now;
    }
    [[nodiscard]] bool isScheduled() const
    {
        return m_preferences.values().scheduled;
    }
    [[nodiscard]] QString from() const;
    [[nodiscard]] QString to() const;
    [[nodiscard]] int warmth() const
    {
        return m_preferences.values().warmth;
    }
    [[nodiscard]] int temperature() const
    {
        return m_preferences.values().temperature();
    }
    void setNow(bool now);
    void setScheduled(bool scheduled);
    void setFrom(const QString &text);
    void setTo(const QString &text);
    void setWarmth(int warmth);

    // To turn it off while the schedule has it on also ends the schedule, as in the prototype.
    Q_INVOKABLE void toggle();
    // Whether the hour already changed it. Called by its timer, and by the tests.
    void look();

Q_SIGNALS:
    void changed();
    // The change was refused or could not be written. The properties keep what is stored.
    void saveFailed();

private:
    void save(const NightPreferences &next);

    std::function<QDateTime()> m_clock;
    StoredValues<NightPreferences> m_preferences;
    KConfigWatcher::Ptr m_watcher;
    WallTimer m_timer;
    bool m_active = false;
};

// Takes the night light to KWin. Only the shell has one.
class NightLightKeeper : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(bool active MEMBER m_active NOTIFY changed)
    Q_PROPERTY(int temperature MEMBER m_temperature NOTIFY changed)

public:
    explicit NightLightKeeper(QObject *parent = nullptr);

Q_SIGNALS:
    void changed();

private:
    void write() const;

    bool m_active = false;
    int m_temperature = NightPreferences{}.temperature();
};
} // namespace Orla
