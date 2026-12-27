#include "reminders.h"

#include "clock.h"
#include "desktop_settings.h"
#include "events.h"
#include "notices.h"
#include "stored_values.h"
#include "time_zone.h"

#include <KConfigGroup>

#include <QQmlEngine>
#include <QStandardPaths>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
constexpr auto subject = "event-"_L1;
constexpr qint64 mostLate = 60; // Seconds. The computer may have been asleep a moment ago.
constexpr int nextDays = 7;     // How far to wait for an event. Then it looks again.

QDateTime startOf(const AgendaItem &item)
{
    return {QDate::fromString(item.day, Qt::ISODate), QTime::fromString(item.time, u"HH:mm"_s)};
}

QString keyOf(const AgendaItem &item)
{
    return u"%1T%2 %3"_s.arg(item.day, item.time, item.id);
}
} // namespace

Reminders::Reminders(Events *events, Notices *notices, DesktopSettings *desktop, KSharedConfig::Ptr state, Now now,
                     QObject *parent)
    : QObject(parent), m_events(events), m_notices(notices), m_desktop(desktop), m_state(std::move(state)),
      m_now(now ? std::move(now) : Now([] { return QDateTime::currentDateTime(); }))
{
    if (m_state) {
        m_told = m_state->group(u"Reminders"_s).readEntry("Told", QStringList());
    }
    connect(&m_timer, &WallTimer::reached, this, [this] { look(Cause::Time); });
    connect(&TimeZone::ofThisComputer(), &TimeZone::changed, this, [this] { look(Cause::Time); });
    connect(events, &Events::changed, this, [this] { look(Cause::Change); });
    // When there is somebody to see it.
    QMetaObject::invokeMethod(this, [this] { look(Cause::Time); }, Qt::QueuedConnection);
}

Reminders *Reminders::create(QQmlEngine *engine, QJSEngine *)
{
    const KSharedConfig::Ptr state = usesDefaultPreferences()
                                         ? KSharedConfig::Ptr()
                                         : KSharedConfig::openConfig(u"orla/reminders"_s, KConfig::SimpleConfig,
                                                                     QStandardPaths::GenericStateLocation);
    return new Reminders(engine->singletonInstance<Events *>("Orla.Calendar", "Events"),
                         engine->singletonInstance<Notices *>("Orla.Services", "Notices"),
                         engine->singletonInstance<DesktopSettings *>("Orla.Settings", "Desktop"), state, {}, engine);
}

QString Reminders::dayOf(const QString &notice) const
{
    const QString start = "orla-"_L1 + subject;
    if (!notice.startsWith(start)) {
        return {};
    }
    const QString day = m_events->named(notice.sliced(start.size())).day;
    // The event may be gone by now.
    return day.isEmpty() ? m_now().date().toString(Qt::ISODate) : day;
}

// Tells everything of today that already began.
void Reminders::look(Cause cause)
{
    const QDateTime now = m_now();
    const QStringList before = m_told;
    const QString yesterday = now.date().addDays(-1).toString(Qt::ISODate);
    m_told.removeIf([&yesterday](const QString &key) { return key.left(yesterday.size()) < yesterday; });
    QList<AgendaItem> due = m_events->of(now.date().toString(Qt::ISODate));
    due.removeIf([this, &now](const AgendaItem &item) {
        return item.time.isEmpty() || startOf(item) > now || m_told.contains(keyOf(item));
    });
    for (const AgendaItem &item : std::as_const(due)) {
        m_told.append(keyOf(item));
    }
    // Before they are told, so that nothing can tell them twice.
    if (m_state && m_told != before) {
        m_state->group(u"Reminders"_s).writeEntry("Told", m_told);
        m_state->syncNow();
    }
    for (const AgendaItem &item : std::as_const(due)) {
        const bool late = startOf(item).secsTo(now) > mostLate;
        // One that was written down for an hour that had already passed is no news.
        if (!late || cause == Cause::Time) {
            tell(item, late);
        }
    }
    wait(now);
}

void Reminders::tell(const AgendaItem &item, bool late)
{
    const QString time = clockText(QTime::fromString(item.time, u"HH:mm"_s), m_desktop->hours24());
    m_notices->tell(subject + item.id, item.title.isEmpty() ? tr("Event") : item.title,
                    late ? tr("It began at %1").arg(time) : tr("It begins now, at %1").arg(time),
                    u"org.orla.Calendar.desktop"_s);
}

void Reminders::wait(const QDateTime &now)
{
    QDateTime next;
    for (int i = 0; i < nextDays && !next.isValid(); ++i) {
        const QList<AgendaItem> items = m_events->of(now.date().addDays(i).toString(Qt::ISODate));
        for (const AgendaItem &item : items) {
            if (!item.time.isEmpty() && startOf(item) > now) {
                next = startOf(item);
                break;
            }
        }
    }
    if (!next.isValid()) {
        next = now.addDays(nextDays);
    }
    m_timer.wakeAt(QDateTime::currentDateTime().addMSecs(now.msecsTo(next)));
}
} // namespace Orla
