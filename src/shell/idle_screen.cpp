#include "idle_screen.h"

#include <KIdleTime>

namespace Orla
{
IdleScreen::IdleScreen(QObject *parent) : QObject(parent)
{
    connect(KIdleTime::instance(), &KIdleTime::timeoutReached, this, [this](int timeout) {
        if (timeout == m_timeout && m_monitors.isSupported()) {
            m_monitors.switchMode(KScreen::Dpms::Off);
        }
    });
}

IdleScreen::~IdleScreen()
{
    setTime(0);
}

void IdleScreen::setTime(int milliseconds)
{
    if (milliseconds == m_time) {
        return;
    }
    if (m_time > 0) {
        KIdleTime::instance()->removeIdleTimeout(m_timeout);
    }
    m_time = milliseconds;
    m_timeout = m_time > 0 ? KIdleTime::instance()->addIdleTimeout(m_time) : 0;
    Q_EMIT timeChanged();
}
} // namespace Orla
