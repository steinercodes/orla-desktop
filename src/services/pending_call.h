#pragma once

#include <QDBusError>
#include <QDBusPendingCall>
#include <QDBusPendingCallWatcher>
#include <QTimer>

#include <chrono>

namespace Orla
{
// Calls the function with the answer, in the thread of "context", and never when that is gone by then.
template <typename Function>
void whenAnswered(const QDBusPendingCall &call, QObject *context, Function function)
{
    auto *watcher = new QDBusPendingCallWatcher(call, context);
    QObject::connect(watcher, &QDBusPendingCallWatcher::finished, context,
                     [function = std::move(function)](QDBusPendingCallWatcher *answer) {
                         answer->deleteLater();
                         function(QDBusPendingCall(*answer));
                     });
} // Its context owns it. NOLINT(clang-analyzer-cplusplus.NewDeleteLeaks)

// Whether the service is there and only had no time for it, as at the start of a busy computer. Then it is worth to ask
// again after a pause.
[[nodiscard]] inline bool wasSilent(const QDBusPendingCall &answer)
{
    const QDBusError::ErrorType error = answer.error().type();
    return error == QDBusError::NoReply || error == QDBusError::Timeout || error == QDBusError::TimedOut;
}
constexpr std::chrono::seconds pauseAfterSilence{2};
} // namespace Orla
