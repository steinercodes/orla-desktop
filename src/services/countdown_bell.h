#pragma once

#include "countdown.h"
#include "desktop_settings.h"
#include "notices.h"
#include "wall_timer.h"

namespace Orla
{
// Tells the person that the time of the timer is over, once, whatever happened to the window where it was started. For
// the shell, which is there as long as the session.
class CountdownBell : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    // Its notice, as Notices knows it.
    static constexpr auto subject = "timer";

    CountdownBell(Countdown *countdown, Notices *notices, DesktopSettings *desktop, QObject *parent = nullptr);
    static CountdownBell *create(QQmlEngine *engine, QJSEngine *);

    // Whether a notice is the one of the timer.
    Q_INVOKABLE [[nodiscard]] static bool isOwn(const QString &notice);

Q_SIGNALS:
    // Time for the alarm. Not when it ended long ago, while there was no session.
    void rang();

private:
    void look();

    Countdown *m_countdown;
    Notices *m_notices;
    DesktopSettings *m_desktop;
    std::optional<Moment> m_told; // When the one that it told last began.
    WallTimer m_timer;
};
} // namespace Orla
