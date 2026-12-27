#include "primary_output_monitor.h"

#include "primary_output.h"

#include <KScreen/Config>
#include <KScreen/ConfigMonitor>
#include <KScreen/GetConfigOperation>
#include <KScreen/Output>

namespace orla::proof {

PrimaryOutputMonitor::PrimaryOutputMonitor(QObject *parent)
    : QObject(parent)
{
    auto *operation = new KScreen::GetConfigOperation;
    connect(operation, &KScreen::GetConfigOperation::finished, this, [this, operation] {
        if (operation->hasError() || !operation->config()) {
            Q_EMIT unavailable(operation->errorString());
            return;
        }
        m_config = operation->config();
        KScreen::ConfigMonitor::instance()->addConfig(m_config);
        connect(KScreen::ConfigMonitor::instance(), &KScreen::ConfigMonitor::configurationChanged,
                this, &PrimaryOutputMonitor::update);
        update();
    });
}

void PrimaryOutputMonitor::update()
{
    QList<OutputState> states;
    const KScreen::OutputList outputs = m_config->outputs();
    for (const KScreen::OutputPtr &output : outputs) {
        states.append({.name = output->name(), .enabled = output->isEnabled(), .priority = output->priority()});
    }
    Q_EMIT primaryChanged(primaryOutput(states));
}

} // namespace orla::proof
