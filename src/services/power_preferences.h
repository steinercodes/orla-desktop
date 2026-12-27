#pragma once

#include "stored_values.h"

#include <QObject>
#include <QtQmlIntegration/qqmlintegration.h>

class QJSEngine;
class QQmlEngine;

namespace Orla
{
struct PowerValues {
    int screenOff = 10;       // Minutes without anybody, or 0 for never.
    bool showPercent = false; // Of the battery, in the bar.

    bool operator==(const PowerValues &) const = default;

    [[nodiscard]] static PowerValues read(const KConfigGroup &group);
    [[nodiscard]] Entries entries() const;
    [[nodiscard]] bool isValid() const;
};

// What the person chose about energy, for Orla itself.
class PowerPreferences : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(int screenOff READ screenOff WRITE setScreenOff NOTIFY changed)
    Q_PROPERTY(bool showPercent READ showsPercent WRITE setShowPercent NOTIFY changed)

public:
    explicit PowerPreferences(const KSharedConfig::Ptr &config, QObject *parent = nullptr);
    static PowerPreferences *create(QQmlEngine *engine, QJSEngine *);

    [[nodiscard]] int screenOff() const
    {
        return m_stored.values().screenOff;
    }
    void setScreenOff(int minutes);
    [[nodiscard]] bool showsPercent() const
    {
        return m_stored.values().showPercent;
    }
    void setShowPercent(bool shows);

Q_SIGNALS:
    void changed();

private:
    void store(const PowerValues &next);

    StoredValues<PowerValues> m_stored;
    KConfigWatcher::Ptr m_watcher;
};
} // namespace Orla
