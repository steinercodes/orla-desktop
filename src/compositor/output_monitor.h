#pragma once

#include <QObject>
#include <QSharedPointer>

namespace KScreen
{
class Config;
}

namespace Orla
{
class OutputModel;

// Keeps the model equal to the monitors of the session. Qt tells the monitors, and KScreen which one is the primary,
// because plain Wayland has no primary monitor.
class OutputMonitor : public QObject
{
    Q_OBJECT

public:
    explicit OutputMonitor(OutputModel &model, QObject *parent = nullptr);

private:
    void readScreens();
    void readPrimary();

    OutputModel &m_model;
    QSharedPointer<KScreen::Config> m_config;
};
} // namespace Orla
