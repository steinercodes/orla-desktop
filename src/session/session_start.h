#pragma once

#include "session_environment.h"

#include <QDBusConnection>
#include <QObject>
#include <QProcess>
#include <QTimer>

namespace Orla
{
// The session from the login to the end: first KWin, then what other programs need to know about it, then the shell.
// When any of the two is over, so is the session, and nothing of it stays behind. For the login screen, nobody else
// needs to know anything: no program opens there.
class SessionStart : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.orla.Start")

public:
    static constexpr const char *service = "org.orla.Start";
    static constexpr const char *path = "/org/orla/Start";
    static constexpr const char *target = "orla-session.target";

    SessionStart(SessionEnvironment environment, QString prefix, QString system, Purpose purpose = Purpose::Desktop,
                 QObject *parent = nullptr);

    // Why it cannot begin here, or nothing. Nothing was changed until then.
    [[nodiscard]] static QString refusal(const QProcessEnvironment &environment, const QDBusConnection &bus);
    // "extra" is for KWin, such as the size of a session without a monitor.
    void begin(const QStringList &extra);
    // Ends the program, then KWin.
    void end(int code);

public Q_SLOTS:
    // KWin runs orla-start --ready each time that it opens, which calls this with its displays.
    Q_SCRIPTABLE void Ready(const QVariantMap &displays);

private:
    void publish();
    void openProgram();
    void finish();

    SessionEnvironment m_environment;
    QString m_prefix;
    QString m_system;
    QProcessEnvironment m_displays;
    QProcess m_compositor;
    QProcess m_program; // The one that keeps the shell open, or the login screen.
    Purpose m_purpose;
    QTimer m_opening;
    int m_code = 0;
    bool m_isReady = false;
    bool m_isEnding = false;
};
} // namespace Orla
