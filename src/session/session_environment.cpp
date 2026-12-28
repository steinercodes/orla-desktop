#include "session_environment.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFileInfo>

using namespace Qt::StringLiterals;

namespace Orla
{
SessionEnvironment::SessionEnvironment(const QProcessEnvironment &before, QString prefix)
    : m_before(before), m_prefix(std::move(prefix))
{
    // Of a session of Plasma that ended, for example. With them, programs would look for a desktop that is not there.
    for (const auto &name : {u"KDE_FULL_SESSION"_s, u"KDE_SESSION_VERSION"_s, u"KDE_SESSION_UID"_s,
                             u"KDE_APPLICATIONS_AS_SCOPE"_s, u"SESSION_MANAGER"_s, u"QT_QPA_PLATFORM"_s}) {
        m_before.remove(name);
    }
}

QString SessionEnvironment::compositorConfig() const
{
    const QString own = m_before.value(u"XDG_CONFIG_HOME"_s);
    return (QDir::isAbsolutePath(own) ? own : m_before.value(u"HOME"_s) + "/.config"_L1) + "/orla/compositor"_L1;
}

QString SessionEnvironment::compositorServices() const
{
    // KDE puts these in the name, since each of them gives another list.
    QCryptographicHash others(QCryptographicHash::Sha1);
    for (const auto &name : {u"XDG_DATA_DIRS"_s, u"LANGUAGE"_s, u"LC_ALL"_s, u"LC_MESSAGES"_s, u"LANG"_s}) {
        others.addData(m_before.value(name).toUtf8() + '\0');
    }
    const QString own = m_before.value(u"XDG_CACHE_HOME"_s);
    return (QDir::isAbsolutePath(own) ? own : m_before.value(u"HOME"_s) + "/.cache"_L1) +
           "/orla/compositor/ksycoca6_"_L1 + QLatin1StringView(others.result().toHex());
}

bool SessionEnvironment::makeCompositorConfig() const
{
    const QString place = compositorConfig();
    if (!QDir().mkpath(place)) {
        return false;
    }
    // Relative, for a home that moves. KConfig puts a new file in the place of the old one, and this still finds it.
    const QString target = u"../../orlarc"_s;
    const QFileInfo link(place + "/orlarc"_L1);
    if (link.isSymLink()) {
        if (link.readSymLink() == target) {
            return true;
        }
        QFile::remove(link.filePath());
    }
    return QFile::link(target, link.filePath());
}

QProcessEnvironment SessionEnvironment::forCompositor() const
{
    QProcessEnvironment result = m_before;
    const QString others = m_before.value(u"XDG_CONFIG_DIRS"_s);
    result.insert(u"XDG_CONFIG_DIRS"_s,
                  m_prefix + "/share/orla/compositor:"_L1 + (others.isEmpty() ? u"/etc/xdg"_s : others));
    result.insert(u"XDG_CONFIG_HOME"_s, compositorConfig());
    result.insert(u"KDESYCOCA"_s, compositorServices());
    result.insert(u"XDG_CURRENT_DESKTOP"_s, u"Orla"_s);
    // Qt would send the text of the field of the password to the program for virtual keyboards, which the account can
    // choose (ADR 0004).
    result.remove(u"QT_IM_MODULE"_s);
    result.insert(u"QT_IM_MODULES"_s, u"compose"_s);
    // And it would open the portals, which are of no use there.
    result.insert(u"QT_NO_XDG_DESKTOP_PORTAL"_s, u"1"_s);
    return result;
}

QProcessEnvironment SessionEnvironment::forPerson(const QProcessEnvironment &displays) const
{
    QProcessEnvironment result = m_before;
    for (const QString &name : displayNames()) {
        displays.contains(name) ? result.insert(name, displays.value(name)) : result.remove(name);
    }
    result.insert(u"XDG_CURRENT_DESKTOP"_s, u"Orla"_s);
    result.insert(u"XDG_SESSION_DESKTOP"_s, u"orla"_s);
    result.insert(u"XDG_SESSION_TYPE"_s, u"wayland"_s);
    // Applications of Qt that know how to do it stay open when KWin comes back after a failure.
    result.insert(u"QT_WAYLAND_RECONNECT"_s, u"1"_s);
    result.insert(u"ORLA_COMPOSITOR_CONFIG"_s, compositorConfig());
    return result;
}

QProcessEnvironment SessionEnvironment::toPublish(const QProcessEnvironment &displays) const
{
    const QProcessEnvironment all = forPerson(displays);
    QProcessEnvironment result;
    for (const QString &name : all.keys()) {
        const bool isLanguage = name == "LANG"_L1 || name == "LANGUAGE"_L1 || name.startsWith("LC_"_L1);
        if (isLanguage || name == "PATH"_L1 || toWithdraw().contains(name)) {
            result.insert(name, all.value(name));
        }
    }
    return result;
}

QStringList SessionEnvironment::displayNames()
{
    return {u"WAYLAND_DISPLAY"_s, u"DISPLAY"_s, u"XAUTHORITY"_s};
}

QStringList SessionEnvironment::toWithdraw()
{
    return displayNames() + QStringList{u"XDG_CURRENT_DESKTOP"_s, u"XDG_SESSION_DESKTOP"_s, u"XDG_SESSION_TYPE"_s,
                                        u"QT_WAYLAND_RECONNECT"_s, u"ORLA_COMPOSITOR_CONFIG"_s};
}

QStringList SessionEnvironment::compositorArguments(Purpose purpose)
{
    // The layout of the keyboard is the one of the computer.
    const QStringList both{u"--locale1"_s, u"--no-kactivities"_s};
    return purpose == Purpose::Login ? both + QStringList{u"--no-lockscreen"_s, u"--no-global-shortcuts"_s}
                                     : both + QStringList{u"--xwayland"_s};
}
} // namespace Orla
