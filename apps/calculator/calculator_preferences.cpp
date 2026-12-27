#include "calculator_preferences.h"

#include "appearance_settings.h"

#include <QQmlEngine>

using namespace Qt::StringLiterals;

namespace Orla
{
CalculatorValues CalculatorValues::read(const KConfigGroup &group)
{
    return {.scientific = parseBool(group.readEntry("Scientific", QString())).value_or(false)};
}

Entries CalculatorValues::entries() const
{
    return {{u"Scientific"_s, boolText(scientific)}};
}

CalculatorPreferences::CalculatorPreferences(const KSharedConfig::Ptr &config, QObject *parent)
    : QObject(parent), m_stored(config, u"Calculator"_s), m_watcher(KConfigWatcher::create(config))
{
    connect(m_watcher.data(), &KConfigWatcher::configChanged, this, [this](const KConfigGroup &group) {
        if (group.name() == m_stored.name() && m_stored.reload()) {
            Q_EMIT changed();
        }
    });
}

CalculatorPreferences *CalculatorPreferences::create(QQmlEngine *engine, QJSEngine *)
{
    return new CalculatorPreferences(AppearanceSettings::openConfig(), engine);
}

void CalculatorPreferences::setScientific(bool isScientific)
{
    if (isScientific == this->isScientific()) {
        return;
    }
    (void)m_stored.save({.scientific = isScientific});
    (void)m_stored.reload(); // What is stored is what counts.
    Q_EMIT changed();
}
} // namespace Orla
