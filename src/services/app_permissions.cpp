#include "app_permissions.h"

#include <QQmlEngine>

#include <algorithm>
#include <array>
#include <optional>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
struct Place {
    QLatin1StringView kind;
    QLatin1StringView table;
    QLatin1StringView id;
};
// In the order in which the person sees them. The names are those of xdp-types.h of xdg-desktop-portal.
constexpr std::array places{
    Place{"screenshot"_L1, "screenshot"_L1, "screenshot"_L1},
    Place{"camera"_L1, "devices"_L1, "camera"_L1},
    Place{"location"_L1, "location"_L1, "location"_L1},
    Place{"notifications"_L1, "notifications"_L1, "notification"_L1},
    Place{"inhibit"_L1, "inhibit"_L1, "inhibit"_L1},
    Place{"gamemode"_L1, "gamemode"_L1, "gamemode"_L1},
};

const Place *placeOf(const QString &kind)
{
    const auto found = std::ranges::find_if(places, [&kind](const Place &place) { return kind == place.kind; });
    return found == places.end() ? nullptr : &*found;
}

// Nothing for one that is asked every time, which is as if it had no answer.
std::optional<bool> isAllowed(const QStringList &permissions)
{
    const QString first = permissions.value(0).toLower();
    if (first.isEmpty() || first == "ask"_L1) {
        return std::nullopt;
    }
    // A location is allowed by how exact it is.
    return first != "no"_L1 && first != "none"_L1;
}
} // namespace

AppPermissions::AppPermissions(const QDBusConnection &bus, QObject *parent) : QObject(parent), m_store(bus)
{
    connect(&m_store, &PermissionStore::appeared, this, &AppPermissions::readAll);
    connect(&m_store, &PermissionStore::changed, this, [this](const QString &table, const QString &id) {
        for (const Place &place : places) {
            if (m_watching && place.table == table && place.id == id) {
                read(place.kind);
            }
        }
    });
}

AppPermissions *AppPermissions::create(QQmlEngine *engine, QJSEngine *)
{
    return new AppPermissions(QDBusConnection::sessionBus(), engine);
}

void AppPermissions::setWatching(bool watching)
{
    if (watching == m_watching) {
        return;
    }
    m_watching = watching;
    readAll();
    Q_EMIT watchingChanged();
}

void AppPermissions::readAll()
{
    if (m_watching) {
        for (const Place &place : places) {
            read(place.kind);
        }
    }
}

QList<AppPermission> AppPermissions::all() const
{
    QList<AppPermission> result;
    for (const Place &place : places) {
        result += m_found.value(place.kind);
    }
    return result;
}

void AppPermissions::read(const QString &kind)
{
    const Place *place = placeOf(kind);
    m_store.read(place->table, place->id, [this, kind](const StoredPermissions &permissions, bool reachable) {
        QList<AppPermission> found;
        for (const auto &[application, stored] : permissions.asKeyValueRange()) {
            const auto allowed = isAllowed(stored);
            if (allowed && found.size() < most) {
                found.append({.kind = kind, .application = application, .allowed = *allowed});
            }
        }
        m_available = reachable;
        m_found.insert(kind, found);
        Q_EMIT changed();
    });
}

void AppPermissions::withdraw(const QString &kind, const QString &application)
{
    const Place *place = placeOf(kind);
    if (!place) {
        return;
    }
    // Without an answer of their own, the service would ask the unidentified ones only once.
    if (kind == "screenshot"_L1 && application.isEmpty()) {
        m_store.write(place->table, place->id, application, {u"ask"_s});
    } else {
        m_store.forget(place->table, place->id, application);
    }
}
} // namespace Orla
