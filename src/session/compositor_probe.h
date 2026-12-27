#pragma once

#include <QDeadlineTimer>
#include <QObject>
#include <QSocketNotifier>

#include <chrono>
#include <memory>

namespace Orla
{
// Whether there is still a compositor for the shell. The existence of its socket does not tell: one that is closing
// lets go of the programs before it removes the socket, and one that failed takes a moment until another answers there.
class CompositorProbe : public QObject
{
    Q_OBJECT

public:
    // Then it counts as there, because a computer that is only busy is no reason to end a session.
    static constexpr std::chrono::milliseconds patience = std::chrono::seconds(10);

    using QObject::QObject;
    ~CompositorProbe() override;
    Q_DISABLE_COPY_MOVE(CompositorProbe)

    // Answers later with one of the signals.
    void ask();

Q_SIGNALS:
    void answered();
    void gone();

private:
    void attempt();
    void attemptLater();
    void listen();
    void letGo();

    QDeadlineTimer m_deadline;
    std::unique_ptr<QSocketNotifier> m_notifier;
    int m_socket = -1;
};
} // namespace Orla
