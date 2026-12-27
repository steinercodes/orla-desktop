#include "airplane_mode.h"

#include "appearance_settings.h"

#include <QQmlEngine>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
constexpr int patience = 5000; // Milliseconds.
} // namespace

RadioPreferences RadioPreferences::read(const KConfigGroup &group)
{
    const auto text = [&group](const char *key) { return group.readEntry(key, QString()); };
    const RadioPreferences defaults;
    return {.airplane = parseBool(text("Airplane")).value_or(defaults.airplane),
            .wifi = parseBool(text("Wifi")).value_or(defaults.wifi),
            .bluetooth = parseBool(text("Bluetooth")).value_or(defaults.bluetooth)};
}

Entries RadioPreferences::entries() const
{
    return {{u"Airplane"_s, boolText(airplane)}, {u"Wifi"_s, boolText(wifi)}, {u"Bluetooth"_s, boolText(bluetooth)}};
}

AirplaneMode::AirplaneMode(Network *network, Bluetooth *bluetooth, const KSharedConfig::Ptr &config, QObject *parent)
    : QObject(parent), m_network(network), m_bluetooth(bluetooth), m_preferences(config, u"Radios"_s),
      m_watcher(KConfigWatcher::create(config))
{
    connect(m_watcher.data(), &KConfigWatcher::configChanged, this, [this](const KConfigGroup &group) {
        if (group.name() == m_preferences.name() && m_preferences.reload()) {
            m_wifiQuiet = m_bluetoothQuiet = false;
            m_patience.start();
            Q_EMIT changed();
        }
    });
    connect(network, &Network::changed, this, &AirplaneMode::look);
    connect(bluetooth, &Bluetooth::changed, this, &AirplaneMode::look);
    m_patience.setSingleShot(true);
    m_patience.setInterval(patience);
    // Another program turned something on, maybe before this one began, or a service refused.
    connect(&m_patience, &QTimer::timeout, this, [this] {
        if (isOn() && (m_network->isEnabled() || m_bluetooth->isEnabled())) {
            RadioPreferences next = m_preferences.values();
            next.airplane = false;
            save(next);
        }
    });
    m_patience.start();
}

AirplaneMode *AirplaneMode::create(QQmlEngine *engine, QJSEngine *)
{
    return new AirplaneMode(engine->singletonInstance<Network *>("Orla.Services", "Network"),
                            engine->singletonInstance<Bluetooth *>("Orla.Services", "Bluetooth"),
                            AppearanceSettings::openConfig(), engine);
}

void AirplaneMode::look()
{
    if (!isOn()) {
        return;
    }
    const auto wasChosen = [](bool available, bool enabled, bool &quiet) {
        const bool chosen = quiet && enabled;
        quiet = available && !enabled;
        return chosen;
    };
    const bool wifi = wasChosen(m_network->isAvailable(), m_network->isEnabled(), m_wifiQuiet);
    const bool bluetooth = wasChosen(m_bluetooth->isAvailable(), m_bluetooth->isEnabled(), m_bluetoothQuiet);
    if (wifi || bluetooth) {
        setOn(false);
    } else if ((m_network->isEnabled() || m_bluetooth->isEnabled()) && !m_patience.isActive()) {
        // One that appeared like that, which is not what the person asked now.
        m_patience.start();
    }
}

void AirplaneMode::setOn(bool on)
{
    if (on == isOn()) {
        return;
    }
    RadioPreferences next = m_preferences.values();
    next.airplane = on;
    m_wifiQuiet = m_bluetoothQuiet = false;
    if (on) {
        next.wifi = m_network->isEnabled();
        next.bluetooth = m_bluetooth->isEnabled();
        save(next);
        m_patience.start();
        if (next.wifi) {
            m_network->setEnabled(false);
        }
        if (next.bluetooth) {
            m_bluetooth->setEnabled(false);
        }
        look(); // Nothing was on.
        return;
    }
    save(next);
    if (next.wifi && !m_network->isEnabled()) {
        m_network->setEnabled(true);
    }
    if (next.bluetooth && !m_bluetooth->isEnabled()) {
        m_bluetooth->setEnabled(true);
    }
}

void AirplaneMode::save(const RadioPreferences &next)
{
    (void)m_preferences.save(next);
    (void)m_preferences.reload(); // Also when it was not stored, to show what counts.
    Q_EMIT changed();
}
} // namespace Orla
