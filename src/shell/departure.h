#pragma once

#include "power_actions.h"

#include <QObject>
#include <QtQmlIntegration/qqmlintegration.h>

class QJSEngine;
class QQmlEngine;

namespace Orla
{
class Shell;

// Restarts, turns off and suspends the computer for the person. Before the first two there is a question, and every
// window closes, so that each program can ask what to do with what is not stored.
class Departure : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    // The person has to answer about "action".
    Q_PROPERTY(bool asking READ isAsking NOTIFY changed)
    Q_PROPERTY(Orla::PowerActions::Action action READ action NOTIFY changed)
    // The programs that do not let it happen. With any of them there is nothing to confirm.
    Q_PROPERTY(QList<Orla::PowerBlock> blocks READ blocks NOTIFY changed)

public:
    Departure(Shell &shell, PowerActions &actions, QObject *parent = nullptr);
    static Departure *create(QQmlEngine *engine, QJSEngine *);

    [[nodiscard]] bool isAsking() const
    {
        return m_asking;
    }
    [[nodiscard]] PowerActions::Action action() const
    {
        return m_action;
    }
    [[nodiscard]] QList<PowerBlock> blocks() const
    {
        return m_blocks;
    }

    // Suspends at once. The others wait for confirm().
    Q_INVOKABLE void begin(Orla::PowerActions::Action action);
    Q_INVOKABLE void confirm();
    Q_INVOKABLE void giveUp();

Q_SIGNALS:
    void changed();
    // A short text for the person.
    void message(const QString &text);

private:
    enum class Step : quint8 { Nothing, Asking, Closing, Checking };

    void look(Step step, PowerActions::Action action);
    void found(PowerActions::Action action, const QList<PowerBlock> &blocks);
    void refused(PowerActions::Action action);

    Shell &m_shell;
    PowerActions &m_actions;
    Step m_step = Step::Nothing;
    PowerActions::Action m_action = PowerActions::Suspend;
    QList<PowerBlock> m_blocks;
    bool m_asking = false;
};
} // namespace Orla
