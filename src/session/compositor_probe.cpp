#include "compositor_probe.h"

#include <QFile>
#include <QTimer>

#include <algorithm>
#include <array>
#include <cerrno>
#include <cstdint>
#include <utility>

#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
constexpr std::chrono::milliseconds betweenAttempts{100};
// wl_display.sync, which every compositor answers: the object, the size with the number of the request, and a new
// object.
constexpr std::array<std::uint32_t, 3> question{1, 12U << 16U, 2};

QByteArray socketPath()
{
    const QString name = qEnvironmentVariable("WAYLAND_DISPLAY");
    return name.isEmpty() || name.startsWith(u'/')
               ? QFile::encodeName(name)
               : QFile::encodeName(qEnvironmentVariable("XDG_RUNTIME_DIR") + u'/' + name);
}
} // namespace

CompositorProbe::~CompositorProbe()
{
    letGo();
}

void CompositorProbe::ask()
{
    m_deadline.setRemainingTime(patience);
    QTimer::singleShot(0, this, &CompositorProbe::attempt);
}

void CompositorProbe::attempt()
{
    letGo();
    const QByteArray path = socketPath();
    sockaddr_un address{};
    address.sun_family = AF_UNIX;
    // Without a name there is nothing to ask, and Qt chooses the compositor by itself.
    if (path.isEmpty() || path.size() >= qsizetype(sizeof address.sun_path) || m_deadline.hasExpired()) {
        Q_EMIT answered();
        return;
    }
    std::ranges::copy(path, std::begin(address.sun_path));
    m_socket = ::socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC | SOCK_NONBLOCK, 0);
    if (::connect(m_socket, reinterpret_cast<const sockaddr *>(&address), sizeof address) != 0) {
        if (errno == ENOENT || errno == ECONNREFUSED) {
            Q_EMIT gone();
        } else {
            attemptLater();
        }
        return;
    }
    if (::send(m_socket, question.data(), sizeof question, MSG_NOSIGNAL) != ssize_t(sizeof question)) {
        attemptLater();
        return;
    }
    m_notifier = std::make_unique<QSocketNotifier>(m_socket, QSocketNotifier::Read);
    connect(m_notifier.get(), &QSocketNotifier::activated, this, &CompositorProbe::listen, Qt::QueuedConnection);
    // One that never answers and never lets go.
    QTimer::singleShot(m_deadline.remainingTimeAsDuration(), m_notifier.get(), [this] { attempt(); });
}

void CompositorProbe::attemptLater()
{
    QTimer::singleShot(betweenAttempts, this, &CompositorProbe::attempt);
}

void CompositorProbe::listen()
{
    if (m_socket < 0) {
        return;
    }
    char first = 0;
    const bool said = ::recv(m_socket, &first, 1, 0) > 0;
    letGo();
    if (said) {
        Q_EMIT answered();
    } else {
        attemptLater();
    }
}

void CompositorProbe::letGo()
{
    if (m_notifier) {
        // It can be the one that is calling.
        m_notifier->setEnabled(false);
        m_notifier.release()->deleteLater();
    }
    if (m_socket >= 0) {
        ::close(std::exchange(m_socket, -1));
    }
}
} // namespace Orla
