#pragma once

#include <QDateTime>
#include <QObject>
#include <QSocketNotifier>

#include <memory>

namespace Orla
{
// Tells when the clock of the system reaches a moment, and at once when that clock is set. The time that the computer
// is suspended counts too, which a QTimer would miss.
class WallTimer : public QObject
{
    Q_OBJECT

public:
    explicit WallTimer(QObject *parent = nullptr);
    ~WallTimer() override;

    // Takes the place of the moment before. One that already passed is reached at once.
    void wakeAt(const QDateTime &moment);
    void stop();
    [[nodiscard]] bool isActive() const
    {
        return m_active;
    }

Q_SIGNALS:
    // The timer is stopped by then. When the clock was set, the moment may still be ahead.
    void reached();

private:
    int m_descriptor = -1;
    bool m_active = false;
    std::unique_ptr<QSocketNotifier> m_notifier;
};
} // namespace Orla
