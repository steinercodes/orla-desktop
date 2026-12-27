#pragma once

#include "notices.h"

#include <QByteArray>
#include <QDBusConnection>
#include <QObject>
#include <QTimer>
#include <QtQmlIntegration/qqmlintegration.h>

class QJSEngine;
class QQmlEngine;

namespace Orla
{
// The notices of the session for the other programs of Orla: src/services/notice_book.h. They are the ones that the
// person already has in a file of theirs, so any program of this account could read them. A sandboxed one reaches
// neither the file nor this name, which is why it is of ownBus().
class NoticeCommands : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_CLASSINFO("D-Bus Interface", "org.orla.Shell.Notices")

public:
    NoticeCommands(QDBusConnection bus, Notices *notices, QObject *parent = nullptr);
    ~NoticeCommands() override;
    static NoticeCommands *create(QQmlEngine *engine, QJSEngine *);
    Q_DISABLE_COPY_MOVE(NoticeCommands)

public Q_SLOTS:
    // JSON with "serving" and "notices", from the newest: src/services/notice_json.h.
    Q_SCRIPTABLE [[nodiscard]] QString List() const;
    // As a PNG, or nothing. Its name is the part of Notice::picture before the "/".
    Q_SCRIPTABLE [[nodiscard]] QByteArray Picture(const QString &id) const;
    Q_SCRIPTABLE void SetRead(const QString &id, bool read);
    Q_SCRIPTABLE void ReadAll();
    Q_SCRIPTABLE void Remove(const QString &id);
    Q_SCRIPTABLE void Clear();
    // As a click in the shell itself. The token lets what opens take the focus.
    Q_SCRIPTABLE void Open(const QString &id, const QString &activationToken);
    Q_SCRIPTABLE void Choose(const QString &id, const QString &action, const QString &activationToken);

Q_SIGNALS:
    Q_SCRIPTABLE void Changed();
    // Only for one that is still there.
    void openRequested(const QString &id, const QString &activationToken);
    void choiceRequested(const QString &id, const QString &action, const QString &activationToken);

private:
    QDBusConnection m_bus;
    Notices *m_notices;
    QTimer m_teller; // Once for all that changes in a moment.
};
} // namespace Orla
