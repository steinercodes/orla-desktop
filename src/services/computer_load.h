#pragma once

#include "load_reader.h"

#include <QObject>
#include <QThreadPool>
#include <QTimer>

#include <chrono>
#include <memory>

class QJSEngine;
class QQmlEngine;

namespace Orla
{
// How much of the computer is in use, for who looks at it. It only reads while it is active, away from the interface.
class ComputerLoad : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(bool active READ isActive WRITE setActive NOTIFY activeChanged)
    // Reads less often.
    Q_PROPERTY(bool saving MEMBER m_saving NOTIFY activeChanged)
    // There are values. They stay, as they were, while it is not active.
    Q_PROPERTY(bool known READ isKnown NOTIFY changed)
    // In percent, and -1 for what this computer does not tell.
    Q_PROPERTY(int processor READ processor NOTIFY changed)
    Q_PROPERTY(int memory READ memory NOTIFY changed)
    Q_PROPERTY(int graphics READ graphics NOTIFY changed)
    Q_PROPERTY(QList<Orla::PartTemperature> temperatures READ temperatures NOTIFY changed)

public:
    using MakeReader = std::function<std::shared_ptr<LoadReader>()>;
    // From the first reading to the second, which is the first one with the processor.
    static constexpr std::chrono::milliseconds firstPace{250};
    static constexpr std::chrono::milliseconds usualPace{2000};
    static constexpr std::chrono::milliseconds savingPace{6000};

    explicit ComputerLoad(MakeReader makeReader, QObject *parent = nullptr);
    static ComputerLoad *create(QQmlEngine *engine, QJSEngine *);

    [[nodiscard]] bool isActive() const
    {
        return m_active;
    }
    void setActive(bool active);

    [[nodiscard]] bool isKnown() const
    {
        return m_known;
    }
    [[nodiscard]] int processor() const
    {
        return m_values.processor;
    }
    [[nodiscard]] int memory() const
    {
        return m_values.memory;
    }
    [[nodiscard]] int graphics() const
    {
        return m_values.graphics;
    }
    [[nodiscard]] const QList<PartTemperature> &temperatures() const
    {
        return m_values.temperatures;
    }

Q_SIGNALS:
    void activeChanged();
    void changed();

private:
    void read();
    void take(const LoadValues &values);

    MakeReader m_makeReader;
    std::shared_ptr<LoadReader> m_reader; // Only its thread uses it.
    LoadValues m_values;
    QTimer m_next;
    int m_round = 0;       // What was asked before the last start does not count.
    bool m_begins = false; // The next values are the first ones.
    bool m_active = false;
    bool m_saving = false;
    bool m_known = false;
    QThreadPool m_thread; // The last one, so that it ends before the rest goes away.
};
} // namespace Orla
