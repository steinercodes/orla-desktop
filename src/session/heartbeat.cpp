#include "heartbeat.h"

#include <QSocketNotifier>

#include <cerrno>
#include <fcntl.h>
#include <unistd.h>

namespace Orla
{
HeartbeatSender::HeartbeatSender(QObject *parent) : QObject(parent)
{
    bool isNumber = false;
    const int pipe = qEnvironmentVariableIntValue(Heartbeat::variable, &isNumber);
    // Not for the applications that the shell starts.
    qunsetenv(Heartbeat::variable);
    if (!isNumber || pipe <= STDERR_FILENO || ::fcntl(pipe, F_SETFD, FD_CLOEXEC) != 0) {
        return;
    }
    m_pipe = pipe;
    ::fcntl(m_pipe, F_SETFL, O_NONBLOCK);
    connect(&m_timer, &QTimer::timeout, this, &HeartbeatSender::beat);
    m_timer.start(Heartbeat::interval);
    beat();
}

HeartbeatSender::~HeartbeatSender()
{
    if (m_pipe >= 0) {
        ::close(m_pipe);
    }
}

void HeartbeatSender::beat()
{
    // A full pipe has enough to tell that it is alive.
    if (::write(m_pipe, "", 1) < 0 && errno != EAGAIN && errno != EINTR) {
        m_timer.stop();
    }
}

HeartbeatListener::HeartbeatListener(std::chrono::milliseconds patience, QObject *parent) : QObject(parent)
{
    if (::pipe2(m_ends.data(), O_CLOEXEC | O_NONBLOCK) != 0) {
        m_ends = {-1, -1};
        return; // Without it nothing is watched, and everything else works.
    }
    auto *notifier = new QSocketNotifier(m_ends[0], QSocketNotifier::Read, this);
    connect(notifier, &QSocketNotifier::activated, this, &HeartbeatListener::listen);
    m_silence.setSingleShot(true);
    m_silence.setInterval(patience);
    connect(&m_silence, &QTimer::timeout, this, &HeartbeatListener::silent);
    // It says so for the first time before it draws anything.
    m_silence.start();
}

HeartbeatListener::~HeartbeatListener()
{
    letGo();
    if (m_ends[0] >= 0) {
        ::close(m_ends[0]);
    }
}

void HeartbeatListener::letGo()
{
    if (m_ends[1] >= 0) {
        ::close(std::exchange(m_ends[1], -1));
    }
}

void HeartbeatListener::listen()
{
    std::array<char, 64> bytes{};
    const ssize_t count = ::read(m_ends[0], bytes.data(), bytes.size());
    if (count > 0) {
        m_silence.start();
    } else if (count == 0) {
        // It ended, and that is told by its process.
        m_silence.stop();
        if (auto *notifier = findChild<QSocketNotifier *>()) {
            notifier->setEnabled(false);
        }
    }
}
} // namespace Orla
