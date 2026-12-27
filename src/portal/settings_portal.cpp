#include "settings_portal.h"

#include <QDBusConnection>
#include <QDBusMetaType>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
const QString appearanceNamespace = u"org.freedesktop.appearance"_s;
} // namespace

QDBusArgument &operator<<(QDBusArgument &argument, const AccentColor &color)
{
    argument.beginStructure();
    argument << color.red << color.green << color.blue;
    argument.endStructure();
    return argument;
}

const QDBusArgument &operator>>(const QDBusArgument &argument, AccentColor &color)
{
    argument.beginStructure();
    argument >> color.red >> color.green >> color.blue;
    argument.endStructure();
    return argument; // As Qt declares it. NOLINT(bugprone-return-const-ref-from-parameter)
}

bool asksFor(const QStringList &patterns, const QString &name)
{
    return patterns.isEmpty() || std::ranges::any_of(patterns, [&name](const QString &pattern) {
               return pattern.isEmpty() || pattern == name ||
                      (pattern.endsWith(u'*') && name.startsWith(QStringView(pattern).chopped(1)));
           });
}

SettingsPortal::SettingsPortal(const SharedAppearance &appearance, QObject *parent)
    : QDBusAbstractAdaptor(parent), m_appearance(appearance)
{
    qDBusRegisterMetaType<AccentColor>();
    qDBusRegisterMetaType<SettingsByNamespace>();
    m_told = appearance.values();
    // A new theme changes several of them, one after the other.
    m_settled.setSingleShot(true);
    m_settled.setInterval(0);
    connect(&m_settled, &QTimer::timeout, this, &SettingsPortal::tell);
    connect(&appearance, &SharedAppearance::changed, &m_settled, qOverload<>(&QTimer::start));
}

SettingsByNamespace SettingsPortal::ReadAll(const QStringList &namespaces) const
{
    return asksFor(namespaces, appearanceNamespace) ? SettingsByNamespace{{appearanceNamespace, m_appearance.values()}}
                                                    : SettingsByNamespace();
}

QDBusVariant SettingsPortal::Read(const QString &name, const QString &key, const QDBusMessage &message) const
{
    const QVariant value = name == appearanceNamespace ? m_appearance.values().value(key) : QVariant();
    if (!value.isValid()) {
        message.setDelayedReply(true);
        QDBusConnection::sessionBus().send(
            message.createErrorReply(u"org.freedesktop.portal.Error.NotFound"_s, u"Requested setting not found"_s));
    }
    return QDBusVariant(value);
}

void SettingsPortal::tell()
{
    const QVariantMap now = m_appearance.values();
    const QVariantMap before = std::exchange(m_told, now);
    for (const auto &[key, value] : now.asKeyValueRange()) {
        if (before.value(key) != value) {
            Q_EMIT SettingChanged(appearanceNamespace, key, QDBusVariant(value));
        }
    }
}
} // namespace Orla
