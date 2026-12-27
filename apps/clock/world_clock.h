#pragma once

#include "clock.h"
#include "desktop_settings.h"
#include "item_model.h"
#include "stored_values.h"

#include <QObject>
#include <QtQmlIntegration/qqmlintegration.h>

namespace Orla
{
struct ClockValues {
    static constexpr qsizetype mostCities = 50;

    // The ones of O.S.cities in design/Relogio.dc.html.
    QStringList cities{QStringLiteral("America/Noronha"), QStringLiteral("Europe/Lisbon"),
                       QStringLiteral("Asia/Tokyo")};

    bool operator==(const ClockValues &) const = default;
    // A list without any is a choice. A city that nobody knows is left out.
    [[nodiscard]] static ClockValues read(const KConfigGroup &group);
    [[nodiscard]] Entries entries() const;
    [[nodiscard]] bool isValid() const;
};

// A city as the window shows it.
struct City {
    Q_GADGET
    QML_VALUE_TYPE(city)
    Q_PROPERTY(QString zone MEMBER id)
    Q_PROPERTY(QString name MEMBER name)
    Q_PROPERTY(QString country MEMBER country)
    Q_PROPERTY(QString time MEMBER time)
    Q_PROPERTY(QString difference MEMBER difference)

public:
    QString id;
    QString name;
    QString country;
    QString time;
    QString difference; // "+3 h, amanhã".

    bool operator==(const City &) const = default;
};

// The time in the cities that this person chose, and those that can be chosen.
class WorldClock : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    // Each row is a City, as "entry". In the order in which they were chosen.
    Q_PROPERTY(QAbstractItemModel *cities READ cities CONSTANT)
    Q_PROPERTY(int count READ count NOTIFY changed)

public:
    explicit WorldClock(QObject *parent = nullptr);

    [[nodiscard]] QAbstractItemModel *cities()
    {
        return &m_cities;
    }
    [[nodiscard]] int count() const
    {
        return m_cities.rowCount();
    }
    [[nodiscard]] const QList<City> &all() const
    {
        return m_cities.items();
    }

    // Those that the design offers and are not there yet.
    Q_INVOKABLE [[nodiscard]] QList<Orla::City> offered() const;
    // The others with this in the name of the city or of its country. First the cities and then the countries that
    // begin with it. All of them without a text.
    Q_INVOKABLE [[nodiscard]] QList<Orla::City> found(const QString &text) const;
    Q_INVOKABLE void add(const QString &zone);
    Q_INVOKABLE void remove(const QString &zone);

    // For the tests: shows this moment and stops.
    Q_INVOKABLE void setNow(const QDateTime &now);

Q_SIGNALS:
    void changed();
    // The choice of the person was not stored.
    void saveFailed();

private:
    [[nodiscard]] City describe(const QString &zone) const;
    void look();
    void change(const QStringList &cities);

    KSharedConfig::Ptr m_config;
    StoredValues<ClockValues> m_stored;
    KConfigWatcher::Ptr m_watcher;
    DesktopSettings m_desktop;
    Clock m_clock; // Tells when the minute changes.
    QDateTime m_now;
    bool m_stopped = false;
    ItemModel<City> m_cities;
};

// "+3 h", "−1 h, ontem" or "Mesmo horário": what the clock of the other place shows more or less than the one here.
[[nodiscard]] QString differenceText(const QDateTime &here, const QDateTime &there);
} // namespace Orla
