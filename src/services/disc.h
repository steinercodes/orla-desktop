#pragma once

#include <QObject>
#include <QString>
#include <QtQmlIntegration/qqmlintegration.h>

namespace Orla
{
// A part of a drive that a person can take out, with files of its own. Most drives have only one.
struct Disc {
    Q_GADGET
    QML_VALUE_TYPE(disc)
    Q_PROPERTY(QString id MEMBER id)
    Q_PROPERTY(QString drive MEMBER drive)
    Q_PROPERTY(QString name MEMBER name)
    Q_PROPERTY(QString kind MEMBER kind)
    Q_PROPERTY(QString state MEMBER state)
    Q_PROPERTY(QString step MEMBER step)
    Q_PROPERTY(QString folder MEMBER folder)
    Q_PROPERTY(qint64 size MEMBER size)
    Q_PROPERTY(qint64 free MEMBER free)

public:
    QString id{};
    QString drive{}; // They leave together.
    QString name{};
    QString kind{};   // "disc", "card" or "optical".
    QString state{};  // "closed", "open", "locked" for one that wants its password, or "unknown" without any format.
    QString step{};   // "", "opening" or "ejecting".
    QString folder{}; // Only while it is open.
    qint64 size = 0;
    qint64 free = -1; // Not known.

    bool operator==(const Disc &) const = default;
};
} // namespace Orla
