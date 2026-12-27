#pragma once

#include "stored_values.h"

#include <QObject>
#include <QtQmlIntegration/qqmlintegration.h>

class QJSEngine;
class QQmlEngine;

namespace Orla
{
struct CalculatorValues {
    // With the keys of the functions.
    bool scientific = false;

    bool operator==(const CalculatorValues &) const = default;
    [[nodiscard]] static CalculatorValues read(const KConfigGroup &group);
    [[nodiscard]] Entries entries() const;
    [[nodiscard]] static bool isValid()
    {
        return true;
    }
};

class CalculatorPreferences : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(bool scientific READ isScientific WRITE setScientific NOTIFY changed)

public:
    explicit CalculatorPreferences(const KSharedConfig::Ptr &config, QObject *parent = nullptr);
    static CalculatorPreferences *create(QQmlEngine *engine, QJSEngine *);

    [[nodiscard]] bool isScientific() const
    {
        return m_stored.values().scientific;
    }
    void setScientific(bool isScientific);

Q_SIGNALS:
    void changed();

private:
    StoredValues<CalculatorValues> m_stored;
    KConfigWatcher::Ptr m_watcher;
};
} // namespace Orla
