#include "output_monitor.h"

#include "output_model.h"

#include <KScreen/Config>
#include <KScreen/ConfigMonitor>
#include <KScreen/GetConfigOperation>
#include <KScreen/Output>

#include <QGuiApplication>
#include <QLoggingCategory>
#include <QScreen>

Q_LOGGING_CATEGORY(lcOutputs, "orla.outputs")

namespace Orla
{
OutputMonitor::OutputMonitor(OutputModel &model, QObject *parent) : QObject(parent), m_model(model)
{
    const auto follow = [this](QScreen *screen) {
        connect(screen, &QScreen::geometryChanged, this, &OutputMonitor::readScreens);
    };
    const QList<QScreen *> screens = QGuiApplication::screens();
    std::ranges::for_each(screens, follow);
    // Direct: the windows of a monitor that left must be gone before Qt moves them to another one.
    connect(qGuiApp, &QGuiApplication::screenAdded, this, [this, follow](QScreen *screen) {
        follow(screen);
        readScreens();
    });
    connect(qGuiApp, &QGuiApplication::screenRemoved, this, &OutputMonitor::readScreens);
    readScreens();

    // A private bus cannot start the program that libkscreen uses otherwise. Not for the applications that are opened.
    qputenv("KSCREEN_BACKEND_INPROCESS", "1");
    auto *operation = new KScreen::GetConfigOperation; // Deletes itself.
    connect(operation, &KScreen::GetConfigOperation::finished, this, [this, operation] {
        qunsetenv("KSCREEN_BACKEND_INPROCESS");
        if (operation->hasError() || !operation->config()) {
            qCWarning(lcOutputs) << "The primary monitor is not known, so the first one is used:"
                                 << operation->errorString();
            return;
        }
        m_config = operation->config();
        KScreen::ConfigMonitor::instance()->addConfig(m_config);
        connect(KScreen::ConfigMonitor::instance(), &KScreen::ConfigMonitor::configurationChanged, this,
                &OutputMonitor::readPrimary);
        readPrimary();
    });
}

void OutputMonitor::readScreens()
{
    QList<Output> outputs;
    const QList<QScreen *> screens = QGuiApplication::screens();
    for (const QScreen *screen : screens) {
        outputs.append({.name = screen->name(), .geometry = screen->geometry()});
    }
    m_model.setOutputs(outputs);
}

// The same rule as KWin: the enabled monitor with the lowest priority.
void OutputMonitor::readPrimary()
{
    const KScreen::OutputList outputs = m_config->outputs();
    const KScreen::Output *primary = nullptr;
    for (const KScreen::OutputPtr &output : outputs) {
        if (output->isEnabled() && (!primary || output->priority() < primary->priority())) {
            primary = output.data();
        }
    }
    if (primary) {
        m_model.setPrimary(primary->name());
    }
}
} // namespace Orla
