#pragma once

#include "moment.h"
#include "stored_values.h"

#include <QDateTime>
#include <QObject>
#include <QtQmlIntegration/qqmlintegration.h>

class QJSEngine;
class QQmlEngine;

namespace Orla
{
struct CountdownValues {
    static constexpr Range range{60, 86340}; // Seconds: from a minute to one minute less than a day.

    int total = 300;
    qint64 left = 300'000;           // Milliseconds, at the last start or pause.
    std::optional<Moment> started{}; // Only while it runs.

    bool operator==(const CountdownValues &) const = default;
    // Every value that is missing or not valid becomes the default one, on its own.
    [[nodiscard]] static CountdownValues read(const KConfigGroup &group);
    [[nodiscard]] Entries entries() const;
    [[nodiscard]] bool isValid() const;
};

// The timer of this person: O.tm of design/orla-core.js. No program counts. What is stored is when it began, so it goes
// on without any window, and every program tells the same.
class Countdown : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    // In seconds.
    Q_PROPERTY(int total READ total NOTIFY changed)
    Q_PROPERTY(bool running READ isRunning NOTIFY changed)

public:
    explicit Countdown(const KSharedConfig::Ptr &config, MomentSource now = &Moment::now, QObject *parent = nullptr);
    static Countdown *create(QQmlEngine *engine, QJSEngine *);

    [[nodiscard]] int total() const
    {
        return m_stored.values().total;
    }
    [[nodiscard]] bool isRunning() const
    {
        return m_stored.values().started.has_value();
    }
    // In milliseconds, at this moment.
    Q_INVOKABLE [[nodiscard]] qint64 left() const;
    // When it ends, or when it did. Only while it runs.
    Q_INVOKABLE [[nodiscard]] QDateTime end() const;
    // Which one of all it is, while it runs.
    [[nodiscard]] const std::optional<Moment> &started() const
    {
        return m_stored.values().started;
    }
    // How long ago it ended, in milliseconds. 0 while there is something left.
    [[nodiscard]] qint64 late() const;

    // Another time, which does not run yet. What is too much or too little becomes the nearest one that is not.
    Q_INVOKABLE void set(int seconds);
    // Starts it, stops it, or goes on. At its end it begins again.
    Q_INVOKABLE void toggle();
    Q_INVOKABLE void reset();
    // Its time is over. False when it is not, or when another program was faster. True also when it could not be
    // stored: the person has to know about the time anyway.
    Q_INVOKABLE bool finish();

Q_SIGNALS:
    void changed();
    // The choice of the person was not stored.
    void saveFailed();

private:
    void refresh();
    void save(const CountdownValues &next);

    KSharedConfig::Ptr m_config;
    StoredValues<CountdownValues> m_stored;
    KConfigWatcher::Ptr m_watcher;
    MomentSource m_now;
};
} // namespace Orla
