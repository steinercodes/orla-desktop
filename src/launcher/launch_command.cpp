#include "launch_command.h"

#include <KIO/DesktopExecParser>
#include <KService>
#include <KShell>

#include <QStandardPaths>

namespace Orla
{
std::expected<QStringList, LaunchProblem> launchCommand(const KService &service, const QStringList &terminal,
                                                        const QList<QUrl> &files)
{
    const QString exec = service.exec().trimmed();
    if (exec.isEmpty()) {
        return std::unexpected(LaunchProblem::NoCommand);
    }
    // The parser of KIO gives the entries with special characters outside of quotes to /bin/sh. The specification of
    // desktop entries does not allow them, so they are refused before they get there.
    KShell::Errors error = KShell::NoError;
    KShell::splitArgs(exec, KShell::AbortOnMeta, &error);
    if (error != KShell::NoError) {
        return std::unexpected(LaunchProblem::InvalidCommand);
    }
    // Only these three: with the whole service, the parser would add the terminal of KDE and its request for a
    // password.
    const KService plain(service.name(), exec, service.icon());
    QStringList command = KIO::DesktopExecParser(plain, files).resultingArguments();
    if (command.isEmpty() || QStandardPaths::findExecutable(command.constFirst()).isEmpty()) {
        return std::unexpected(LaunchProblem::MissingProgram);
    }
    if (service.terminal()) {
        if (terminal.isEmpty()) {
            return std::unexpected(LaunchProblem::NoTerminal);
        }
        command = terminal + command;
    }
    return command;
}
} // namespace Orla
