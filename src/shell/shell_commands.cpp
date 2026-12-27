#include "shell_commands.h"

#include "own_bus.h"

#include <QDBusError>
#include <QLoggingCategory>

using namespace Qt::StringLiterals;

Q_LOGGING_CATEGORY(lcShell, "orla.shell")

namespace Orla
{
ShellCommands::ShellCommands(QObject *parent) : QObject(parent)
{
    QDBusConnection bus = ownBus();
    if (!bus.registerObject(u"/org/orla/Shell"_s, this,
                            QDBusConnection::ExportScriptableSlots | QDBusConnection::ExportScriptableSignals) ||
        !bus.registerService(u"org.orla.Shell"_s)) {
        qCWarning(lcShell) << "Other programs cannot ask the shell:" << bus.lastError().message();
    }
}

void ShellCommands::ToggleLauncher()
{
    Q_EMIT launcherRequested();
}

void ShellCommands::FocusBar()
{
    Q_EMIT barRequested();
}

void ShellCommands::FocusDock()
{
    Q_EMIT dockRequested();
}

void ShellCommands::ToggleOverview()
{
    Q_EMIT overviewRequested();
}

void ShellCommands::setState(const QString &state)
{
    if (state != m_state) {
        m_state = state;
        Q_EMIT StateChanged();
    }
}

void ShellCommands::OpenSettings(const QString &section, const QString &activationToken)
{
    // It becomes an argument of a program, and is never one of its options.
    if (std::ranges::all_of(section, [](QChar letter) { return letter.isLetter(); })) {
        Q_EMIT settingsRequested(section, activationToken);
    }
}

void ShellCommands::AddDesktop()
{
    Q_EMIT newDesktopRequested();
}

void ShellCommands::RenameDesktop(const QString &id, const QString &name)
{
    const QString line = name.simplified().left(longestName);
    if (!line.isEmpty()) {
        Q_EMIT desktopNameRequested(id, line);
    }
}

void ShellCommands::MoveDesktop(const QString &id, int step)
{
    Q_EMIT desktopStepRequested(id, step);
}

void ShellCommands::RemoveDesktop(const QString &id)
{
    Q_EMIT desktopRemovalRequested(id);
}

void ShellCommands::ArrangeWindows(const QString &kind)
{
    Q_EMIT arrangementRequested(kind);
}

void ShellCommands::UseWallpaper(const QString &id)
{
    Q_EMIT wallpaperRequested(id);
}

void ShellCommands::ShowWelcome()
{
    Q_EMIT welcomeRequested();
}

void ShellCommands::Leave()
{
    Q_EMIT leaveRequested();
}
} // namespace Orla
