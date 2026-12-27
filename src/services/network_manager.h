#pragma once

#include <QDBusError>
#include <QStringList>
#include <QVariant>

// The names that NetworkManager gives to its things on the bus, and small tools to read them.
namespace Orla::NetworkManager
{
using namespace Qt::StringLiterals;

inline constexpr auto networkService = "org.freedesktop.NetworkManager"_L1; // Also its first interface.
inline constexpr auto managerPath = "/org/freedesktop/NetworkManager"_L1;
inline constexpr auto settingsPath = "/org/freedesktop/NetworkManager/Settings"_L1;
inline constexpr auto settingsInterface = "org.freedesktop.NetworkManager.Settings"_L1;
inline constexpr auto deviceInterface = "org.freedesktop.NetworkManager.Device"_L1;
inline constexpr auto wirelessInterface = "org.freedesktop.NetworkManager.Device.Wireless"_L1;
inline constexpr auto wiredInterface = "org.freedesktop.NetworkManager.Device.Wired"_L1;
inline constexpr auto accessPointInterface = "org.freedesktop.NetworkManager.AccessPoint"_L1;
inline constexpr auto savedInterface = "org.freedesktop.NetworkManager.Settings.Connection"_L1;
inline constexpr auto activeInterface = "org.freedesktop.NetworkManager.Connection.Active"_L1;
inline constexpr auto addressInterface = "org.freedesktop.NetworkManager.IP4Config"_L1;
inline constexpr auto wirelessGroup = "802-11-wireless"_L1;
inline constexpr auto securityGroup = "802-11-wireless-security"_L1;

// Empty for "/", which is how it says that there is none, and the other way around.
[[nodiscard]] QString objectPath(const QVariant &value);
[[nodiscard]] QVariant pathValue(const QString &path);

// With this, a connection belongs to the person, who can change and remove it without being the administrator.
[[nodiscard]] QStringList onlyForMe();
[[nodiscard]] bool isDenied(const QDBusError &error);
} // namespace Orla::NetworkManager
