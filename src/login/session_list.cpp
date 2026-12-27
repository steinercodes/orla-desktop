#include "session_list.h"

#include <KConfigGroup>
#include <KDesktopFile>
#include <KSharedConfig>
#include <KShell>

#include <QDir>
#include <QFileInfo>
#include <QLoggingCategory>
#include <QStandardPaths>

#include <algorithm>

using namespace Qt::StringLiterals;

Q_LOGGING_CATEGORY(lcSessions, "orla.login.sessions")

namespace Orla
{
namespace
{
constexpr auto ownSession = "orla"_L1;

// The command of an entry, without the letters that stand for files.
QStringList commandIn(const QString &text)
{
    KShell::Errors error = KShell::NoError;
    QStringList words = KShell::splitArgs(text, KShell::AbortOnMeta, &error);
    if (error != KShell::NoError) {
        return {};
    }
    words.removeIf([](const QString &word) { return word.size() == 2 && word.startsWith(u'%') && word != "%%"_L1; });
    return words.replaceInStrings(u"%%"_s, u"%"_s);
}

LoginSession sessionIn(const QFileInfo &file)
{
    const KDesktopFile entry(file.absoluteFilePath());
    const KConfigGroup group = entry.desktopGroup();
    LoginSession session{.id = file.completeBaseName(), .name = entry.readName()};
    // With an unusable TryExec, the desktop was removed and its entry was not.
    if (group.readEntry("Hidden", false) || group.readEntry("NoDisplay", false) || !entry.tryExec()) {
        return session;
    }
    session.command = commandIn(group.readEntry("Exec", QString()));
    if (session.name.isEmpty()) {
        session.name = session.id;
    }
    const QStringList desktops = group.readEntry("DesktopNames", QString()).split(u';', Qt::SkipEmptyParts);
    session.environment = {u"XDG_SESSION_TYPE=wayland"_s, u"XDG_SESSION_DESKTOP="_s + session.id,
                           u"DESKTOP_SESSION="_s + session.id};
    if (!desktops.isEmpty()) {
        session.environment.append(u"XDG_CURRENT_DESKTOP="_s + desktops.join(u':'));
    }
    return session;
}

QString defaultMemory()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericStateLocation) + "/orla-login"_L1;
}
} // namespace

QList<LoginSession> installedSessions(const QStringList &directories)
{
    QList<LoginSession> sessions;
    QStringList known;
    for (const QString &directory : directories) {
        const QFileInfoList files = QDir(directory).entryInfoList({u"*.desktop"_s}, QDir::Files | QDir::Readable);
        for (const QFileInfo &file : files) {
            const LoginSession session = sessionIn(file);
            // Also one that is hidden there: that is how somebody takes it away.
            if (!known.contains(session.id)) {
                known.append(session.id);
                if (!session.command.isEmpty()) {
                    sessions.append(session);
                }
            }
        }
    }
    std::ranges::sort(
        sessions, [](const LoginSession &a, const LoginSession &b) { return a.name.localeAwareCompare(b.name) < 0; });
    return sessions;
}

LoginChoices::LoginChoices(QObject *parent)
    : LoginChoices(installedSessions(QStandardPaths::locateAll(QStandardPaths::GenericDataLocation,
                                                               u"wayland-sessions"_s, QStandardPaths::LocateDirectory)),
                   defaultMemory(), parent)
{
}

LoginChoices::LoginChoices(QList<LoginSession> sessions, QString memory, QObject *parent)
    : QObject(parent), m_sessions(std::move(sessions)), m_memory(std::move(memory))
{
}

LoginSession LoginChoices::find(const QString &session) const
{
    const auto found = std::ranges::find(m_sessions, session, &LoginSession::id);
    return found == m_sessions.end() ? LoginSession{} : *found;
}

QString LoginChoices::lastUser() const
{
    return KConfig(m_memory, KConfig::SimpleConfig).group(u"Last"_s).readEntry("User", QString());
}

QString LoginChoices::sessionOf(const QString &user) const
{
    const QString last = KConfig(m_memory, KConfig::SimpleConfig).group(u"Sessions"_s).readEntry(user, QString());
    for (const QString &candidate : {last, QString(ownSession)}) {
        if (!find(candidate).command.isEmpty()) {
            return candidate;
        }
    }
    return m_sessions.isEmpty() ? QString() : m_sessions.constFirst().id;
}

QStringList LoginChoices::commandOf(const QString &session) const
{
    return find(session).command;
}

QStringList LoginChoices::environmentOf(const QString &session) const
{
    return find(session).environment;
}

void LoginChoices::remember(const QString &user, const QString &session)
{
    KConfig memory(m_memory, KConfig::SimpleConfig);
    memory.group(u"Last"_s).writeEntry("User", user);
    memory.group(u"Sessions"_s).writeEntry(user, session);
    if (!memory.syncNow()) {
        qCWarning(lcSessions) << "The choice will not be there the next time";
    }
}
} // namespace Orla
