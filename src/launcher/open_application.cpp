#include "open_application.h"

#include "default_applications.h"
#include "own_group.h"

#include <KService>

#include <QDir>
#include <QLoggingCategory>
#include <QProcess>
#include <QProcessEnvironment>

using namespace Qt::StringLiterals;

Q_LOGGING_CATEGORY(lcLauncher, "orla.launcher")

namespace Orla
{
namespace
{
// The option that a terminal has before the command that it runs. Most of them have the one of xterm.
QString optionOfTerminal(const KService &service)
{
    static const QHash<QString, QString> others{{u"org.gnome.Terminal.desktop"_s, u"--"_s},
                                                {u"org.gnome.Ptyxis.desktop"_s, u"--"_s},
                                                {u"org.gnome.Console.desktop"_s, u"--"_s}};
    const QString told = service.property<QString>(u"X-TerminalArgExec"_s);
    return told.isEmpty() ? others.value(service.storageId(), u"-e"_s) : told;
}

bool startAlone(const KService &service, const QStringList &command, const QString &activationToken)
{
    QProcess process;
    process.setProgram(command.constFirst());
    process.setArguments(command.sliced(1));
    process.setWorkingDirectory(service.workingDirectory().isEmpty() ? QDir::homePath() : service.workingDirectory());
    process.setStandardInputFile(QProcess::nullDevice());
    process.setStandardOutputFile(QProcess::nullDevice());
    process.setStandardErrorFile(QProcess::nullDevice());
    if (!activationToken.isEmpty()) {
        QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
        environment.insert(u"XDG_ACTIVATION_TOKEN"_s, activationToken);
        process.setProcessEnvironment(environment);
    }
    qint64 pid = 0;
    if (!process.startDetached(&pid)) {
        qCWarning(lcLauncher) << service.storageId() << "did not start:" << process.errorString();
        return false;
    }
    giveOwnGroup(service.storageId(), pid);
    return true;
}
} // namespace

std::optional<LaunchProblem> openApplication(const OpenRequest &request)
{
    const KService::Ptr service = KService::serviceByStorageId(request.application);
    if (!service) {
        return LaunchProblem::Unknown;
    }
    QStringList terminal;
    const KService::Ptr emulator =
        service->terminal() ? KService::serviceByStorageId(proposedTerminal(request.terminal)) : KService::Ptr();
    if (emulator) {
        if (const auto command = launchCommand(*emulator, {})) {
            terminal = *command + QStringList{optionOfTerminal(*emulator)};
        }
    }
    QList<QList<QUrl>> groups{request.files};
    if (request.files.size() > 1 && !service->allowMultipleFiles()) {
        groups.clear();
        for (const QUrl &file : request.files) {
            groups.append({file});
        }
    }
    for (const QList<QUrl> &files : std::as_const(groups)) {
        const auto command = launchCommand(*service, terminal, files);
        if (!command) {
            qCWarning(lcLauncher) << request.application << "cannot be opened:" << service->exec();
            return command.error();
        }
        if (!startAlone(*service, *command + request.arguments, request.activationToken)) {
            return LaunchProblem::NotStarted;
        }
    }
    return std::nullopt;
}
} // namespace Orla
