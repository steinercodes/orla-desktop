#include "network_manager.h"

#include <QDBusObjectPath>

#include <array>
#include <pwd.h>
#include <unistd.h>

namespace Orla::NetworkManager
{
QString objectPath(const QVariant &value)
{
    const QString text = value.value<QDBusObjectPath>().path();
    return text == "/"_L1 ? QString() : text;
}

QVariant pathValue(const QString &path)
{
    return QVariant::fromValue(QDBusObjectPath(path.isEmpty() ? u"/"_s : path));
}

QStringList onlyForMe()
{
    std::array<char, 4096> buffer{};
    passwd entry{};
    passwd *found = nullptr;
    if (getpwuid_r(getuid(), &entry, buffer.data(), buffer.size(), &found) != 0 || found == nullptr) {
        return {};
    }
    return {u"user:%1:"_s.arg(QString::fromLocal8Bit(entry.pw_name))};
}

bool isDenied(const QDBusError &error)
{
    return error.name().endsWith("PermissionDenied"_L1) || error.name().endsWith("NotAuthorized"_L1) ||
           error.type() == QDBusError::AccessDenied;
}
} // namespace Orla::NetworkManager
