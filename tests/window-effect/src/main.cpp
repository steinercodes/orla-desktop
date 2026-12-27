#include "kde_shortcut_registry.h"
#include "nested_session_guard.h"

#include <QAction>
#include <QCommandLineParser>
#include <QGuiApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcessEnvironment>
#include <QSocketNotifier>
#include <QTextStream>

#include <unistd.h>

using namespace Qt::StringLiterals;
using namespace orla::proof;

namespace {

constexpr int refusedExitCode = 3;
constexpr int notRegisteredExitCode = 4;

int refuse(const QString &reason)
{
    QTextStream(stderr) << "orla-shortcut: refusing to start: " << reason << Qt::endl;
    return refusedExitCode;
}

void report(const QJsonObject &event)
{
    QTextStream(stdout) << QJsonDocument(event).toJson(QJsonDocument::Compact) << Qt::endl;
}

QString statusName(ClaimStatus status)
{
    switch (status) {
    case ClaimStatus::Registered:
        return u"registered"_s;
    case ClaimStatus::Taken:
        return u"taken"_s;
    case ClaimStatus::Unavailable:
        return u"unavailable"_s;
    case ClaimStatus::Invalid:
        break;
    }
    return u"invalid"_s;
}

int listOwners(const ShortcutRegistry &registry, const QStringList &shortcuts)
{
    if (!registry.isAvailable()) {
        report({{u"status"_s, statusName(ClaimStatus::Unavailable)}});
        return notRegisteredExitCode;
    }
    for (const QString &text : shortcuts) {
        const QKeySequence sequence(text);
        QJsonObject line{{u"shortcut"_s, text}, {u"usable"_s, isUsable(sequence)}};
        if (isUsable(sequence)) {
            line.insert(u"owners"_s, QJsonArray::fromStringList(registry.owners(sequence)));
        }
        report(line);
    }
    return 0;
}

} // namespace

int main(int argc, char *argv[])
{
    if (const auto reason = displayRefusal(QProcessEnvironment::systemEnvironment())) {
        return refuse(*reason);
    }
    QGuiApplication application(argc, argv);
    QCoreApplication::setApplicationName(u"orla-shortcut"_s);
    if (const auto reason = platformRefusal(QGuiApplication::platformName())) {
        return refuse(*reason);
    }

    QCommandLineParser parser;
    parser.setApplicationDescription(u"Registers one global shortcut and reports each use until its input closes."_s);
    parser.addHelpOption();
    const QCommandLineOption ownersOption(u"owners"_s, u"Only list which programs own each shortcut."_s);
    parser.addOption(ownersOption);
    parser.addPositionalArgument(u"shortcut"_s, u"Shortcut, such as Meta+K."_s);
    parser.process(application);
    const QStringList shortcuts = parser.positionalArguments();

    KdeShortcutRegistry registry;
    if (parser.isSet(ownersOption)) {
        return listOwners(registry, shortcuts);
    }
    if (shortcuts.size() != 1) {
        parser.showHelp(1);
    }

    QAction action;
    action.setObjectName(u"proof"_s);
    action.setText(u"Orla shortcut proof"_s);
    QObject::connect(&action, &QAction::triggered, &application, [] { report({{u"status"_s, u"triggered"_s}}); });

    const Claim claim = claimShortcut(registry, action, QKeySequence(shortcuts.constFirst()));
    report({{u"status"_s, statusName(claim.status)}, {u"owners"_s, QJsonArray::fromStringList(claim.owners)}});
    if (claim.status != ClaimStatus::Registered) {
        return notRegisteredExitCode;
    }

    QSocketNotifier input(STDIN_FILENO, QSocketNotifier::Read);
    QObject::connect(&input, &QSocketNotifier::activated, &application, &QCoreApplication::quit);
    return QCoreApplication::exec();
}
