#pragma once

#include <QObject>
#include <QTimer>

#include <array>
#include <chrono>

namespace Orla
{
// A shell that hangs is as bad as one that ended: nothing of the session answers. So it says again and again that it is
// alive, through a pipe that orla-session gives it.
struct Heartbeat {
    static constexpr const char *variable = "ORLA_HEARTBEAT";
    static constexpr std::chrono::milliseconds interval = std::chrono::seconds(5);
    // A computer that is busy with something else is not a reason to end it.
    static constexpr std::chrono::milliseconds patience = std::chrono::seconds(30);
};

// In the shell. Does nothing when nobody listens.
class HeartbeatSender : public QObject
{
    Q_OBJECT

public:
    explicit HeartbeatSender(QObject *parent = nullptr);
    ~HeartbeatSender() override;
    Q_DISABLE_COPY_MOVE(HeartbeatSender)

private:
    void beat();

    int m_pipe = -1;
    QTimer m_timer;
};

// In orla-session, one for each time that the shell opens.
class HeartbeatListener : public QObject
{
    Q_OBJECT

public:
    explicit HeartbeatListener(std::chrono::milliseconds patience = Heartbeat::patience, QObject *parent = nullptr);
    ~HeartbeatListener() override;
    Q_DISABLE_COPY_MOVE(HeartbeatListener)

    // The end for the shell. Closed here with letGo(), after the shell has its own copy.
    [[nodiscard]] int senderEnd() const
    {
        return m_ends[1];
    }
    void letGo();

Q_SIGNALS:
    void silent();

private:
    void listen();

    std::array<int, 2> m_ends{-1, -1};
    QTimer m_silence;
};
} // namespace Orla
