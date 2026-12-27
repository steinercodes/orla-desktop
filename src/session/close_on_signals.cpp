#include "close_on_signals.h"

#include <QSocketNotifier>

#include <csignal>
#include <sys/signalfd.h>

namespace Orla
{
void closeOnSignals(QObject &owner, const std::function<void()> &close)
{
    sigset_t numbers{};
    sigemptyset(&numbers);
    for (const int number : {SIGTERM, SIGINT, SIGHUP}) {
        sigaddset(&numbers, number);
    }
    sigprocmask(SIG_BLOCK, &numbers, nullptr);
    const int descriptor = signalfd(-1, &numbers, SFD_CLOEXEC | SFD_NONBLOCK);
    auto *notifier = new QSocketNotifier(descriptor, QSocketNotifier::Read, &owner);
    QObject::connect(notifier, &QSocketNotifier::activated, &owner, [notifier, close] {
        notifier->setEnabled(false);
        close();
    });
}

void releaseSignals()
{
    sigset_t none{};
    sigemptyset(&none);
    sigprocmask(SIG_SETMASK, &none, nullptr);
}
} // namespace Orla
