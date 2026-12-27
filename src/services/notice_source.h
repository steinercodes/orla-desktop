#pragma once

#include <QAbstractItemModel>
#include <QObject>
#include <QtQmlIntegration/qqmlintegration.h>

namespace Orla
{
// A list of notices, for the parts of the interface that show one: the server itself in the shell (Notices), or what
// another program of Orla knows of it (NoticeBook).
class NoticeSource : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Notices and NoticeBook are the ones that exist")
    // Those to show, the newest first.
    Q_PROPERTY(QAbstractItemModel *all READ all CONSTANT)
    // Of everything that is kept.
    Q_PROPERTY(int count READ count NOTIFY changed)
    Q_PROPERTY(int unread READ unread NOTIFY changed)
    // False while another program receives the notices of the session.
    Q_PROPERTY(bool serving READ isServing NOTIFY changed)

public:
    using QObject::QObject;

    [[nodiscard]] virtual QAbstractItemModel *all() = 0;
    [[nodiscard]] virtual int count() const = 0;
    [[nodiscard]] virtual int unread() const = 0;
    [[nodiscard]] virtual bool isServing() const = 0;

    Q_INVOKABLE virtual void remove(const QString &id) = 0;
    Q_INVOKABLE virtual void setRead(const QString &id, bool read) = 0;
    // These two are about all that is kept, also what is not shown.
    Q_INVOKABLE virtual void readAll() = 0;
    Q_INVOKABLE virtual void clear() = 0;

Q_SIGNALS:
    void changed();
};
} // namespace Orla
