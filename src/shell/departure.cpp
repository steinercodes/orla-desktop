#include "departure.h"

#include "shell.h"

#include <QQmlEngine>

namespace Orla
{
Departure::Departure(Shell &shell, PowerActions &actions, QObject *parent)
    : QObject(parent), m_shell(shell), m_actions(actions)
{
    connect(&m_actions, &PowerActions::blocksFound, this, &Departure::found);
    connect(&m_actions, &PowerActions::refused, this, &Departure::refused);
}

Departure *Departure::create(QQmlEngine *engine, QJSEngine *)
{
    auto *shell = engine->singletonInstance<Shell *>("Orla.Shell", "Shell");
    auto *actions = engine->singletonInstance<PowerActions *>("Orla.Services", "PowerActions");
    return shell && actions ? new Departure(*shell, *actions, engine) : nullptr;
}

void Departure::look(Step step, PowerActions::Action action)
{
    m_step = step;
    m_action = action;
    m_actions.look(action);
}

void Departure::begin(PowerActions::Action action)
{
    if (m_asking || m_step != Step::Nothing) {
        return;
    }
    look(action == PowerActions::Suspend ? Step::Checking : Step::Asking, action);
}

void Departure::found(PowerActions::Action action, const QList<PowerBlock> &blocks)
{
    if (action != m_action) {
        return;
    }
    const Step step = std::exchange(m_step, Step::Nothing);
    if (step == Step::Asking || (step == Step::Checking && !blocks.isEmpty())) {
        // Something may have begun while the windows closed.
        m_blocks = blocks;
        m_asking = true;
        Q_EMIT changed();
    } else if (step == Step::Checking) {
        m_actions.run(action);
    }
}

void Departure::confirm()
{
    if (!m_asking || !m_blocks.isEmpty()) {
        return;
    }
    m_asking = false;
    m_step = Step::Closing;
    Q_EMIT changed();
    m_shell.closeAll(
        m_action == PowerActions::Restart ? Shell::Purpose::Restart : Shell::Purpose::TurnOff,
        [this] { look(Step::Checking, m_action); }, [this] { m_step = Step::Nothing; });
}

void Departure::giveUp()
{
    if (m_asking) {
        m_asking = false;
        m_blocks.clear();
        Q_EMIT changed();
    }
}

void Departure::refused(PowerActions::Action action)
{
    m_step = Step::Nothing;
    switch (action) {
    case PowerActions::Suspend:
        Q_EMIT message(tr("The computer could not be suspended"));
        break;
    case PowerActions::Restart:
        Q_EMIT message(tr("The computer could not be restarted"));
        break;
    case PowerActions::TurnOff:
        Q_EMIT message(tr("The computer could not be turned off"));
        break;
    }
}
} // namespace Orla
