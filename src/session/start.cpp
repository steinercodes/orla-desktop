#include "close_on_signals.h"
#include "exit_codes.h"
#include "requirements.h"
#include "session_start.h"

#include <QCommandLineParser>
#include <QCoreApplication>
#include <QDBusMessage>
#include <QDir>
#include <QLoggingCategory>

#include <systemd/sd-journal.h>

#include <optional>

#include <unistd.h>

using namespace Qt::StringLiterals;

Q_DECLARE_LOGGING_CATEGORY(lcLogin)

// What the login starts for a session of Orla.
//
// Usage: orla-start [--login] [-- ARGUMENTS OF KWIN...]
//
// With --login it opens the login screen instead, for greetd (modelos/greetd.toml).
namespace
{
// Run by KWin, which is the only one that knows its displays.
int tellReady()
{
    const QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
    QVariantMap displays;
    for (const QString &name : Orla::SessionEnvironment::displayNames()) {
        displays.insert(name, environment.value(name));
    }
    QDBusMessage call = QDBusMessage::createMethodCall(QString::fromLatin1(Orla::SessionStart::service),
                                                       QString::fromLatin1(Orla::SessionStart::path),
                                                       QString::fromLatin1(Orla::SessionStart::service), u"Ready"_s);
    call.setArguments({displays});
    return QDBusConnection::sessionBus().call(call).type() == QDBusMessage::ErrorMessage ? 1 : 0;
}

// Greetd leaves the terminal to the session, where nobody reads what it says, and where it would be seen for a moment
// at the end. GDM already gives it the journal.
void leaveTerminal()
{
    if (isatty(STDERR_FILENO) == 0) {
        return;
    }
    const int journal = sd_journal_stream_fd("orla-start", LOG_INFO, 0);
    if (journal < 0) {
        return;
    }
    dup2(journal, STDOUT_FILENO);
    dup2(journal, STDERR_FILENO);
    close(journal);
}
} // namespace

int main(int argc, char **argv)
{
    QCoreApplication application(argc, argv);
    // The first job that ends is not the end of the session.
    QCoreApplication::setQuitLockEnabled(false);
    QCommandLineParser parser;
    parser.addHelpOption();
    QCommandLineOption ready(u"ready"_s);
    ready.setFlags(QCommandLineOption::HiddenFromHelp);
    parser.addOption(ready);
    const QCommandLineOption login(u"login"_s, u"Open the login screen, for greetd."_s);
    parser.addOption(login);
    parser.addPositionalArgument(u"arguments"_s, u"For KWin, after --."_s, u"[-- arguments...]"_s);
    parser.process(application);
    if (parser.isSet(ready)) {
        return tellReady();
    }

    std::optional<Orla::SessionStart> session;
    Orla::closeOnSignals(application, [&session] { session->end(0); });
    const QString prefix = QDir::cleanPath(QCoreApplication::applicationDirPath() + "/.."_L1);
    const QString system = u"/usr"_s; // Of KWin, which only the system brings.
    const auto purpose = parser.isSet(login) ? Orla::Purpose::Login : Orla::Purpose::Desktop;
    const QStringList missing = Orla::missingParts(prefix, system, purpose);
    if (!missing.isEmpty()) {
        qCCritical(lcLogin) << "The session of Orla does not begin without" << missing;
        return Orla::PartsMissing;
    }
    const QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
    const QString reason = Orla::SessionStart::refusal(environment, QDBusConnection::sessionBus());
    if (!reason.isEmpty()) {
        qCCritical(lcLogin).noquote() << reason;
        return Orla::SessionRefused;
    }
    leaveTerminal();
    session.emplace(Orla::SessionEnvironment(environment, prefix), prefix, system, purpose);
    session->begin(parser.positionalArguments());
    return QCoreApplication::exec();
}
