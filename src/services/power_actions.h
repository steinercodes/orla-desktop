#pragma once

#include "bus_object.h"

#include <QtQmlIntegration/qqmlintegration.h>

class QJSEngine;
class QQmlEngine;

namespace Orla
{
// A program that does not let the computer turn off or sleep now, in its own words.
struct PowerBlock {
    Q_GADGET
    QML_VALUE_TYPE(powerBlock)
    Q_PROPERTY(QString who MEMBER who)
    Q_PROPERTY(QString why MEMBER why)

public:
    QString who{};
    QString why{};

    bool operator==(const PowerBlock &) const = default;
};

// Suspends, restarts and turns the computer off, through logind. It never asks the person: who uses it does.
class PowerActions : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    // What this computer and this person can do. All false until logind answers.
    Q_PROPERTY(bool canSuspend READ canSuspend NOTIFY changed)
    Q_PROPERTY(bool canRestart READ canRestart NOTIFY changed)
    Q_PROPERTY(bool canTurnOff READ canTurnOff NOTIFY changed)

public:
    enum Action : quint8 { Suspend, Restart, TurnOff };
    Q_ENUM(Action)

    // A session for development runs on the computer where someone works. There, only invented services get an order.
    [[nodiscard]] static bool isAllowed();

    PowerActions(const QDBusConnection &bus, bool allowed, QObject *parent = nullptr);
    static PowerActions *create(QQmlEngine *engine, QJSEngine *);

    [[nodiscard]] bool can(Action action) const
    {
        return m_possible[action];
    }
    [[nodiscard]] bool canSuspend() const
    {
        return can(Suspend);
    }
    [[nodiscard]] bool canRestart() const
    {
        return can(Restart);
    }
    [[nodiscard]] bool canTurnOff() const
    {
        return can(TurnOff);
    }

    // Looks for those that block it, and tells it with blocksFound().
    Q_INVOKABLE void look(Orla::PowerActions::Action action);
    Q_INVOKABLE void run(Orla::PowerActions::Action action);

Q_SIGNALS:
    void changed();
    void blocksFound(Orla::PowerActions::Action action, const QList<Orla::PowerBlock> &blocks);
    // It was accepted, and the computer is about to do it.
    void accepted(Orla::PowerActions::Action action);
    void refused(Orla::PowerActions::Action action);

private:
    void ask();

    QDBusConnection m_bus;
    bool m_allowed;
    std::array<bool, 3> m_possible{};
    int m_question = 0;
};
} // namespace Orla
