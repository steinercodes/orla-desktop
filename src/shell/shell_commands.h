#pragma once

#include <QObject>
#include <QtQmlIntegration/qqmlintegration.h>

namespace Orla
{
// What other programs of the session may ask the shell, as org.orla.Shell in the session bus: the settings of Orla and
// the tests. The virtual desktops go through here because the compositor only tells them to the shell.
class ShellCommands : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(Commands)
    QML_SINGLETON
    Q_CLASSINFO("D-Bus Interface", "org.orla.Shell")
    // JSON with "desktops", in their order, each with "id", "name", "windows" and "current", with "arranges", which
    // tells whether the compositor can arrange windows, and with "prepared": every window that opens on demand is
    // ready.
    Q_PROPERTY(QString state MEMBER m_state WRITE setState NOTIFY StateChanged)

public:
    // A name of a virtual desktop.
    static constexpr int longestName = 40;

    explicit ShellCommands(QObject *parent = nullptr);

    void setState(const QString &state);

public Q_SLOTS:
    // Opens or closes the menu of applications.
    Q_SCRIPTABLE void ToggleLauncher();
    // Gives the keyboard to the bar or to the dock, until Esc.
    Q_SCRIPTABLE void FocusBar();
    Q_SCRIPTABLE void FocusDock();
    // Opens or closes the overview.
    Q_SCRIPTABLE void ToggleOverview();

    Q_SCRIPTABLE [[nodiscard]] QString State() const
    {
        return m_state;
    }
    Q_SCRIPTABLE void AddDesktop();
    Q_SCRIPTABLE void RenameDesktop(const QString &id, const QString &name);
    // The settings, in one of their sections. The token lets them take the focus.
    Q_SCRIPTABLE void OpenSettings(const QString &section, const QString &activationToken);
    // One or more places after or before.
    Q_SCRIPTABLE void MoveDesktop(const QString &id, int step);
    Q_SCRIPTABLE void RemoveDesktop(const QString &id);
    // All windows of the monitor in use: "grid", "columns" or "cascade".
    Q_SCRIPTABLE void ArrangeWindows(const QString &kind);
    // Only for the virtual desktop in front. The preferences check the name.
    Q_SCRIPTABLE void UseWallpaper(const QString &id);

    // Again, also for who has already seen it.
    Q_SCRIPTABLE void ShowWelcome();

    Q_SCRIPTABLE void Leave();

Q_SIGNALS:
    void launcherRequested();
    void barRequested();
    void dockRequested();
    void overviewRequested();
    void welcomeRequested();
    void leaveRequested();
    void settingsRequested(const QString &section, const QString &activationToken);
    void newDesktopRequested();
    void desktopNameRequested(const QString &id, const QString &name);
    void desktopStepRequested(const QString &id, int step);
    void desktopRemovalRequested(const QString &id);
    void arrangementRequested(const QString &kind);
    void wallpaperRequested(const QString &id);
    Q_SCRIPTABLE void StateChanged();

private:
    QString m_state;
};
} // namespace Orla
