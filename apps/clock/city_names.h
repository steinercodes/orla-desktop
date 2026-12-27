#pragma once

#include <QList>
#include <QString>

namespace Orla
{
// A city that gives its name to a time zone.
struct NamedZone {
    QString id;      // As the system knows the zone: "America/Sao_Paulo".
    QString city;    // In the language of the interface: "São Paulo".
    QString country; // "Brasil".
};

// All of them, by name. Read once, the first time that somebody asks.
[[nodiscard]] const QList<NamedZone> &namedZones();
// One of them, or one without an id.
[[nodiscard]] NamedZone namedZone(const QString &id);
} // namespace Orla
