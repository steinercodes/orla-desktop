#include "countdown_bell.h"

#include "clock.h"
#include "duration_text.h"

#include <QQmlEngine>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
constexpr qint64 mostLate = 60'000; // Milliseconds. The computer may have been asleep a moment ago.
} // namespace

CountdownBell::CountdownBell(Countdown *countdown, Notices *notices, DesktopSettings *desktop, QObject *parent)
    : QObject(parent), m_countdown(countdown), m_notices(notices), m_desktop(desktop)
{
    connect(countdown, &Countdown::changed, this, &CountdownBell::look);
    connect(&m_timer, &WallTimer::reached, this, &CountdownBell::look);
    // When there is somebody to hear it.
    QMetaObject::invokeMethod(this, &CountdownBell::look, Qt::QueuedConnection);
}

CountdownBell *CountdownBell::create(QQmlEngine *engine, QJSEngine *)
{
    return new CountdownBell(engine->singletonInstance<Countdown *>("Orla.Services", "Countdown"),
                             engine->singletonInstance<Notices *>("Orla.Services", "Notices"),
                             engine->singletonInstance<DesktopSettings *>("Orla.Settings", "Desktop"), engine);
}

bool CountdownBell::isOwn(const QString &notice)
{
    return notice == "orla-"_L1 + QLatin1StringView(subject);
}

void CountdownBell::look()
{
    m_timer.stop();
    const std::optional<Moment> started = m_countdown->started();
    if (!started || started == m_told) {
        return;
    }
    if (m_countdown->left() > 0) {
        m_timer.wakeAt(m_countdown->end());
        return;
    }
    const qint64 late = m_countdown->late();
    const QDateTime end = m_countdown->end();
    // Before it is told, so that nothing can tell it twice, not even when it cannot be stored.
    m_told = started;
    if (!m_countdown->finish()) {
        m_told.reset();
        return;
    }
    const QString length = secondsText(qint64(m_countdown->total()) * 1000);
    if (late > mostLate) {
        const QString time = clockText(end.time(), m_desktop->hours24());
        m_notices->tell(
            QLatin1StringView(subject), tr("Time is up"),
            tr("The timer of %1 ended at %2.")
                .arg(length, end.date() == QDate::currentDate() ? time : end.date().toString(u"dd/MM, "_s) + time),
            u"org.orla.Clock.desktop"_s, true);
        return;
    }
    Q_EMIT rang();
    m_notices->tell(QLatin1StringView(subject), tr("Time is up"), tr("The timer of %1 ended.").arg(length),
                    u"org.orla.Clock.desktop"_s, true);
}
} // namespace Orla
