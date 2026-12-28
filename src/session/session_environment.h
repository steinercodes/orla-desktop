#pragma once

#include <QProcessEnvironment>
#include <QStringList>

namespace Orla
{
// What orla-start opens: the desktop of a person, or the login screen, in the account of greetd.
enum class Purpose : quint8 { Desktop, Login };

// What each part of the session finds in its environment.
class SessionEnvironment
{
public:
    // "before" is what the login gave, and "prefix" is where Orla is installed, such as /usr.
    SessionEnvironment(const QProcessEnvironment &before, QString prefix);

    // Where KWin keeps what it changes. It is not the place that Plasma uses, so neither of them changes the other.
    [[nodiscard]] QString compositorConfig() const;
    // Makes that place. The frames of the windows are drawn inside KWin with the preferences of the person, so these
    // are found there too.
    [[nodiscard]] bool makeCompositorConfig() const;
    // The file where KWin keeps its list of the applications. With another place for the preferences, it does not see
    // what the person chose to open each type of file, and its list is not the one of the others. In the same file,
    // each would find that of the other out of date, and make it again without an end.
    [[nodiscard]] QString compositorServices() const;
    // For KWin, and for the program that locks the screen, which KWin starts.
    [[nodiscard]] QProcessEnvironment forCompositor() const;
    // For the shell and the applications, with what KWin told about its displays.
    [[nodiscard]] QProcessEnvironment forPerson(const QProcessEnvironment &displays) const;
    // The part that programs also need when systemd or D-Bus start them.
    [[nodiscard]] QProcessEnvironment toPublish(const QProcessEnvironment &displays) const;
    // The variables with the displays.
    [[nodiscard]] static QStringList displayNames();
    // What nobody should find after the session.
    [[nodiscard]] static QStringList toWithdraw();
    // How KWin is started. The desktop never has --no-lockscreen. At the login there is nothing to lock yet, and
    // nothing that a shortcut or a program for X11 could open.
    [[nodiscard]] static QStringList compositorArguments(Purpose purpose);

private:
    QProcessEnvironment m_before;
    QString m_prefix;
};
} // namespace Orla
