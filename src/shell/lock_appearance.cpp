#include "lock_appearance.h"

#include "compositor_config.h"
#include "stored_values.h"

#include <KConfigGroup>

#include <QLoggingCategory>

using namespace Qt::StringLiterals;

Q_DECLARE_LOGGING_CATEGORY(lcShell)

namespace Orla
{
namespace
{
// True when it was another one.
bool store(KConfigGroup group, const QString &key, const QString &value)
{
    if (group.hasKey(key) && group.readEntry(key, QString()) == value) {
        return false;
    }
    group.writeEntry(key, value);
    return true;
}
} // namespace

LockAppearance::LockAppearance(QObject *parent) : QObject(parent) {}

void LockAppearance::setValues(const QVariantMap &values)
{
    if (values != m_values) {
        m_values = values;
        Q_EMIT changed();
        plan();
    }
}

void LockAppearance::setMinutes(int minutes)
{
    if (minutes != m_minutes) {
        m_minutes = minutes;
        Q_EMIT changed();
        plan();
    }
}

void LockAppearance::plan()
{
    // A style changes many of them at the same time.
    if (!m_planned) {
        m_planned = true;
        QMetaObject::invokeMethod(this, &LockAppearance::write, Qt::QueuedConnection);
    }
}

void LockAppearance::write()
{
    m_planned = false;
    // In the safe mode the appearance is not the one of the person.
    if (usesDefaultPreferences() || m_minutes < 0 || m_values.isEmpty()) {
        return;
    }
    const KSharedConfig::Ptr config = openCompositorConfig(u"kscreenlockerrc"_s);
    KConfigGroup time = config->group(u"Daemon"_s);
    const bool locks = store(time, u"Autolock"_s, boolText(m_minutes > 0));
    // The time stays for when it is on again.
    const bool newTime = m_minutes > 0 && store(time, u"Timeout"_s, QString::number(m_minutes));
    const KConfigGroup look = config->group(u"Greeter"_s).group(u"LnF"_s).group(u"Appearance"_s);
    for (const auto &[key, value] : m_values.asKeyValueRange()) {
        store(look, key, value.typeId() == QMetaType::Bool ? boolText(value.toBool()) : value.toString());
    }
    if (!config->syncNow()) {
        config->markAsClean();
        config->reparseConfiguration();
        qCWarning(lcShell) << "The appearance did not reach the lock screen";
        return;
    }
    if (locks || newTime) {
        Q_EMIT timeWritten();
    }
}
} // namespace Orla
