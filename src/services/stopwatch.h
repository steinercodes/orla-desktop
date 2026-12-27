#pragma once

#include "item_model.h"
#include "moment.h"
#include "stored_values.h"

#include <QObject>
#include <QtQmlIntegration/qqmlintegration.h>

class QJSEngine;
class QQmlEngine;

namespace Orla
{
struct StopwatchValues {
    static constexpr qsizetype mostLaps = 500;

    qint64 kept = 0;                 // Milliseconds, at the last pause.
    std::optional<Moment> started{}; // Only while it runs.
    QList<qint64> laps{};            // When each one ended, in milliseconds since the beginning. The newest first.

    bool operator==(const StopwatchValues &) const = default;
    [[nodiscard]] static StopwatchValues read(const KConfigGroup &group);
    [[nodiscard]] Entries entries() const;
    [[nodiscard]] bool isValid() const;
};

struct Lap {
    Q_GADGET
    QML_VALUE_TYPE(lap)
    Q_PROPERTY(int number MEMBER id)
    Q_PROPERTY(qint64 own MEMBER own)
    Q_PROPERTY(qint64 total MEMBER total)
    // Only when there are at least three of them.
    Q_PROPERTY(bool fastest MEMBER fastest)
    Q_PROPERTY(bool slowest MEMBER slowest)

public:
    int id = 0;
    qint64 own = 0; // Milliseconds.
    qint64 total = 0;
    bool fastest = false;
    bool slowest = false;

    bool operator==(const Lap &) const = default;
};

// The stopwatch of this person: O.sw of design/orla-core.js. As the timer, it goes on without any program.
class Stopwatch : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(bool running READ isRunning NOTIFY changed)
    // It has some time already.
    Q_PROPERTY(bool begun READ isBegun NOTIFY changed)
    // Each row is a Lap, as "entry". The newest first.
    Q_PROPERTY(QAbstractItemModel *laps READ laps CONSTANT)

public:
    explicit Stopwatch(const KSharedConfig::Ptr &config, MomentSource now = &Moment::now, QObject *parent = nullptr);
    static Stopwatch *create(QQmlEngine *engine, QJSEngine *);

    [[nodiscard]] bool isRunning() const
    {
        return m_stored.values().started.has_value();
    }
    [[nodiscard]] bool isBegun() const
    {
        return isRunning() || m_stored.values().kept > 0;
    }
    [[nodiscard]] QAbstractItemModel *laps()
    {
        return &m_laps;
    }
    // In milliseconds, at this moment.
    Q_INVOKABLE [[nodiscard]] qint64 time() const;

    Q_INVOKABLE void toggle();
    // Only while it runs.
    Q_INVOKABLE void lap();
    Q_INVOKABLE void reset();

Q_SIGNALS:
    void changed();
    // The choice of the person was not stored.
    void saveFailed();

private:
    void refresh();
    void save(const StopwatchValues &next);
    void showLaps();

    KSharedConfig::Ptr m_config;
    StoredValues<StopwatchValues> m_stored;
    KConfigWatcher::Ptr m_watcher;
    MomentSource m_now;
    ItemModel<Lap> m_laps;
};
} // namespace Orla
