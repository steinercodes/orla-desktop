#pragma once

#include "agenda_item.h"
#include "wall_timer.h"

#include <KSharedConfig>

#include <QDateTime>
#include <QObject>
#include <QStringList>
#include <QtQmlIntegration/qqmlintegration.h>

#include <functional>

class QJSEngine;
class QQmlEngine;

namespace Orla
{
class DesktopSettings;
class Events;
class Notices;

// Tells the person when an event begins, once. For the shell, which is there as long as the session.
//
// It remembers those that it told and no moment, because another time zone or a new hour may bring one back.
class Reminders : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    using Now = std::function<QDateTime()>;

    // "state" remembers what was told. Without it, only as long as this program runs.
    Reminders(Events *events, Notices *notices, DesktopSettings *desktop, KSharedConfig::Ptr state, Now now = {},
              QObject *parent = nullptr);
    static Reminders *create(QQmlEngine *engine, QJSEngine *);

    // The day of the event of this notice, or empty when it is not one of these.
    Q_INVOKABLE [[nodiscard]] QString dayOf(const QString &notice) const;

private:
    enum class Cause : quint8 { Time, Change };
    void look(Cause cause);
    void tell(const AgendaItem &item, bool late);
    void wait(const QDateTime &now);

    Events *m_events;
    Notices *m_notices;
    DesktopSettings *m_desktop;
    KSharedConfig::Ptr m_state;
    Now m_now;
    QStringList m_told; // Of today and of yesterday.
    WallTimer m_timer{this};
};
} // namespace Orla
