#pragma once

#include "shared_appearance.h"

#include <QDBusAbstractAdaptor>
#include <QDBusArgument>
#include <QDBusContext>
#include <QDBusMessage>
#include <QDBusVariant>
#include <QMap>
#include <QTimer>

namespace Orla
{
// (ddd), each from 0 to 1.
struct AccentColor {
    double red = 0;
    double green = 0;
    double blue = 0;

    bool operator==(const AccentColor &) const = default;
};
QDBusArgument &operator<<(QDBusArgument &argument, const AccentColor &color);
const QDBusArgument &operator>>(const QDBusArgument &argument, AccentColor &color);

using SettingsByNamespace = QMap<QString, QVariantMap>;

// Whether one of these asks for the namespace. A pattern may end with "*", and an empty list asks for all.
[[nodiscard]] bool asksFor(const QStringList &patterns, const QString &name);

// The appearance of Orla for the applications of others, sandboxed or not.
class SettingsPortal : public QDBusAbstractAdaptor
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.impl.portal.Settings")
    Q_PROPERTY(uint version READ version CONSTANT)

public:
    // The appearance has to live longer than the portal.
    SettingsPortal(const SharedAppearance &appearance, QObject *parent);

    [[nodiscard]] uint version() const // NOLINT(readability-convert-member-functions-to-static)
    {
        return 1;
    }

public Q_SLOTS:
    [[nodiscard]] Orla::SettingsByNamespace ReadAll(const QStringList &namespaces) const;
    [[nodiscard]] QDBusVariant Read(const QString &name, const QString &key, const QDBusMessage &message) const;

Q_SIGNALS:
    void SettingChanged(const QString &name, const QString &key, const QDBusVariant &value);

private:
    void tell();

    const SharedAppearance &m_appearance;
    QVariantMap m_told;
    QTimer m_settled;
};
} // namespace Orla
