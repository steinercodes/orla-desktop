#include "wall_timer.h"

#include <QLoggingCategory>

#include <algorithm>
#include <cstdint>
#include <sys/timerfd.h>
#include <unistd.h>

Q_LOGGING_CATEGORY(lcClock, "orla.clock")

namespace Orla
{
WallTimer::WallTimer(QObject *parent)
    : QObject(parent), m_descriptor(timerfd_create(CLOCK_REALTIME, TFD_CLOEXEC | TFD_NONBLOCK))
{
    if (m_descriptor < 0) {
        qCCritical(lcClock, "Nothing can follow the time");
        return;
    }
    m_notifier = std::make_unique<QSocketNotifier>(m_descriptor, QSocketNotifier::Read);
    connect(m_notifier.get(), &QSocketNotifier::activated, this, [this] {
        std::uint64_t times = 0;
        // Fails when the clock was set, which cancels the timer and is just as good a reason.
        static_cast<void>(::read(m_descriptor, &times, sizeof times));
        if (m_active) {
            stop();
            Q_EMIT reached();
        }
    });
}

WallTimer::~WallTimer()
{
    m_notifier.reset();
    if (m_descriptor >= 0) {
        ::close(m_descriptor);
    }
}

void WallTimer::wakeAt(const QDateTime &moment)
{
    // Zero would disarm it.
    const qint64 milliseconds = std::max<qint64>(1, moment.toMSecsSinceEpoch());
    itimerspec next{};
    next.it_value.tv_sec = milliseconds / 1000;
    next.it_value.tv_nsec = milliseconds % 1000 * 1'000'000;
    m_active = timerfd_settime(m_descriptor, TFD_TIMER_ABSTIME | TFD_TIMER_CANCEL_ON_SET, &next, nullptr) == 0;
    if (!m_active) {
        qCWarning(lcClock, "The timer was not armed");
    }
}

void WallTimer::stop()
{
    m_active = false;
    const itimerspec never{};
    timerfd_settime(m_descriptor, 0, &never, nullptr);
}
} // namespace Orla
