#include "heartbeat.h"
#include "requirements.h"
#include "session_environment.h"
#include "session_start.h"

#include <QDir>
#include <QFileInfo>
#include <QSaveFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include <unistd.h>

using namespace Orla;
using namespace Qt::StringLiterals;

class SessionStartTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void missingParts();
    void environmentOfTheCompositor();
    void preferencesInTheCompositor();
    void environmentOfThePerson();
    void published();
    void refusal_data();
    void refusal();
    void aliveShell();
    void silentShell();
    void nobodyListens();
};

namespace
{
void write(const QString &path, bool program)
{
    QVERIFY(QDir().mkpath(QFileInfo(path).path()));
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    if (program) {
        QVERIFY(file.setPermissions(file.permissions() | QFile::ExeOwner));
    }
}

QProcessEnvironment environment(std::initializer_list<std::pair<QString, QString>> values)
{
    QProcessEnvironment result;
    for (const auto &[name, value] : values) {
        result.insert(name, value);
    }
    return result;
}
} // namespace

void SessionStartTest::missingParts()
{
    const QTemporaryDir directory;
    const QString prefix = directory.filePath(u"orla"_s);
    const QString system = directory.filePath(u"usr"_s);
    const QStringList everything = Orla::missingParts(prefix, system);
    QVERIFY(everything.contains(system + "/lib/kscreenlocker_greet"_L1));
    QVERIFY(everything.contains(prefix + "/share/plasma/shells/org.orla.shell/contents/lockscreen/LockScreen.qml"_L1));
    for (const QString &path : everything) {
        write(path, !path.contains("/share/"_L1));
    }
    QCOMPARE(Orla::missingParts(prefix, system), QStringList());
    // One that is there and cannot be run is the same as none.
    const QString locker = system + "/lib/kscreenlocker_greet"_L1;
    QVERIFY(QFile::setPermissions(locker, QFile::ReadOwner));
    QCOMPARE(Orla::missingParts(prefix, system), QStringList{locker});
    QVERIFY(QFile::remove(locker));
    QCOMPARE(Orla::missingParts(prefix, system), QStringList{locker});
    // The login screen locks nothing.
    const QString login = prefix + "/lib/orla/orla-login"_L1;
    QCOMPARE(Orla::missingParts(prefix, system, Orla::Purpose::Login), QStringList{login});
    write(login, true);
    QCOMPARE(Orla::missingParts(prefix, system, Orla::Purpose::Login), QStringList());
}

void SessionStartTest::environmentOfTheCompositor()
{
    const SessionEnvironment session(environment({{u"HOME"_s, u"/home/maria"_s},
                                                  {u"XDG_CONFIG_DIRS"_s, u"/etc/other"_s},
                                                  {u"QT_IM_MODULE"_s, u"ibus"_s},
                                                  {u"QT_IM_MODULES"_s, u"wayland;ibus"_s},
                                                  {u"KDE_FULL_SESSION"_s, u"true"_s},
                                                  {u"LANG"_s, u"pt_BR.UTF-8"_s}}),
                                     u"/usr"_s);
    QCOMPARE(session.compositorConfig(), u"/home/maria/.config/orla/compositor"_s);
    const QProcessEnvironment found = session.forCompositor();
    QCOMPARE(found.value(u"XDG_CONFIG_HOME"_s), session.compositorConfig());
    QCOMPARE(found.value(u"XDG_CONFIG_DIRS"_s), u"/usr/share/orla/compositor:/etc/other"_s);
    QCOMPARE(found.value(u"KDESYCOCA"_s), session.compositorServices());
    QVERIFY(session.compositorServices().startsWith(u"/home/maria/.cache/orla/compositor/ksycoca6_"_s));
    // What is typed in the field of the password stays there.
    QCOMPARE(found.value(u"QT_IM_MODULES"_s), u"compose"_s);
    QVERIFY(!found.contains(u"QT_IM_MODULE"_s));
    QCOMPARE(found.value(u"QT_NO_XDG_DESKTOP_PORTAL"_s), u"1"_s);
    QVERIFY(!found.contains(u"KDE_FULL_SESSION"_s));
    QCOMPARE(found.value(u"LANG"_s), u"pt_BR.UTF-8"_s);
    QVERIFY(!SessionEnvironment::compositorArguments(Orla::Purpose::Desktop).contains(u"--no-lockscreen"_s));
    QVERIFY(SessionEnvironment::compositorArguments(Orla::Purpose::Login).contains(u"--no-global-shortcuts"_s));

    const SessionEnvironment plain(
        environment({{u"HOME"_s, u"/home/maria"_s}, {u"XDG_CONFIG_HOME"_s, u"/data/config"_s}}), u"/usr"_s);
    QCOMPARE(plain.compositorConfig(), u"/data/config/orla/compositor"_s);
    const SessionEnvironment other(
        environment(
            {{u"HOME"_s, u"/home/maria"_s}, {u"XDG_CACHE_HOME"_s, u"/data/cache"_s}, {u"LANG"_s, u"en_US.UTF-8"_s}}),
        u"/usr"_s);
    QVERIFY(other.compositorServices().startsWith(u"/data/cache/orla/compositor/"_s));
    // The names of the applications are in the language of the person.
    QVERIFY(other.compositorServices().section(u'/', -1) != plain.compositorServices().section(u'/', -1));
    QCOMPARE(plain.forCompositor().value(u"XDG_CONFIG_DIRS"_s), u"/usr/share/orla/compositor:/etc/xdg"_s);
}

// The frames of the windows are inside KWin, and follow the preferences of the person (found in spec 0037).
void SessionStartTest::preferencesInTheCompositor()
{
    const QTemporaryDir home;
    const SessionEnvironment session(environment({{u"HOME"_s, home.path()}}), u"/usr"_s);
    const QString inside = session.compositorConfig() + "/orlarc"_L1;
    const QString own = home.filePath(u".config/orlarc"_s);
    QVERIFY(session.makeCompositorConfig());
    QVERIFY(!QFile::exists(own));
    // Also when the file is new, or another one takes its place.
    for (const QByteArray &text : {"[Appearance]\nTheme=dark\n"_ba, "[Appearance]\nTheme=light\n"_ba}) {
        QSaveFile file(own);
        QVERIFY(file.open(QIODevice::WriteOnly) && file.write(text) == text.size() && file.commit());
        QFile found(inside);
        QVERIFY(found.open(QIODevice::ReadOnly));
        QCOMPARE(found.readAll(), text);
        QVERIFY(session.makeCompositorConfig());
    }
    QVERIFY(QFile::remove(inside));
    QVERIFY(QFile::link(u"/nowhere"_s, inside));
    QVERIFY(session.makeCompositorConfig());
    QCOMPARE(QFileInfo(inside).canonicalFilePath(), QFileInfo(own).canonicalFilePath());
    // What somebody else put there stays.
    QVERIFY(QFile::remove(inside));
    QVERIFY(QFile::copy(own, inside));
    QVERIFY(!session.makeCompositorConfig());
    QVERIFY(!QFileInfo(inside).isSymLink());
}

void SessionStartTest::environmentOfThePerson()
{
    const SessionEnvironment session(environment({{u"HOME"_s, u"/home/maria"_s},
                                                  {u"QT_IM_MODULES"_s, u"wayland;ibus"_s},
                                                  {u"XAUTHORITY"_s, u"/of/another"_s}}),
                                     u"/usr"_s);
    const QProcessEnvironment found =
        session.forPerson(environment({{u"WAYLAND_DISPLAY"_s, u"wayland-0"_s}, {u"DISPLAY"_s, u":0"_s}}));
    QCOMPARE(found.value(u"WAYLAND_DISPLAY"_s), u"wayland-0"_s);
    QCOMPARE(found.value(u"DISPLAY"_s), u":0"_s);
    QVERIFY(!found.contains(u"XAUTHORITY"_s));
    QCOMPARE(found.value(u"XDG_CURRENT_DESKTOP"_s), u"Orla"_s);
    QCOMPARE(found.value(u"ORLA_COMPOSITOR_CONFIG"_s), session.compositorConfig());
    // Only KWin has another place and other keyboards.
    QVERIFY(!found.contains(u"XDG_CONFIG_HOME"_s) && !found.contains(u"XDG_CONFIG_DIRS"_s));
    QVERIFY(!found.contains(u"KDESYCOCA"_s));
    QCOMPARE(found.value(u"QT_IM_MODULES"_s), u"wayland;ibus"_s);
}

void SessionStartTest::published()
{
    const SessionEnvironment session(environment({{u"HOME"_s, u"/home/maria"_s},
                                                  {u"PATH"_s, u"/usr/bin"_s},
                                                  {u"LC_TIME"_s, u"pt_BR.UTF-8"_s},
                                                  {u"XDG_SESSION_ID"_s, u"7"_s},
                                                  {u"SECRET"_s, u"x"_s}}),
                                     u"/usr"_s);
    const QProcessEnvironment found = session.toPublish(environment({{u"WAYLAND_DISPLAY"_s, u"wayland-0"_s}}));
    QCOMPARE(found.value(u"PATH"_s), u"/usr/bin"_s);
    QCOMPARE(found.value(u"LC_TIME"_s), u"pt_BR.UTF-8"_s);
    QCOMPARE(found.value(u"WAYLAND_DISPLAY"_s), u"wayland-0"_s);
    QVERIFY(!found.contains(u"SECRET"_s) && !found.contains(u"HOME"_s) && !found.contains(u"XDG_SESSION_ID"_s));
    for (const QString &name : found.keys()) {
        QVERIFY2(SessionEnvironment::toWithdraw().contains(name) || name == "PATH"_L1 || name == "LC_TIME"_L1,
                 qPrintable(name));
    }
}

void SessionStartTest::refusal_data()
{
    QTest::addColumn<QString>("name");
    QTest::addColumn<bool>("refused");
    QTest::newRow("Wayland") << u"WAYLAND_DISPLAY"_s << true;
    QTest::newRow("X11") << u"DISPLAY"_s << true;
    QTest::newRow("neither") << u"LANG"_s << false;
}

void SessionStartTest::refusal()
{
    QFETCH(QString, name);
    QFETCH(bool, refused);
    QCOMPARE(!SessionStart::refusal(environment({{name, u"something"_s}}), QDBusConnection::sessionBus()).isEmpty(),
             refused);
    // Without a bus there is no session either.
    QVERIFY(!SessionStart::refusal({}, QDBusConnection(u"nowhere"_s)).isEmpty());
}

void SessionStartTest::aliveShell()
{
    HeartbeatListener listener(std::chrono::milliseconds(300));
    const QSignalSpy silent(&listener, &HeartbeatListener::silent);
    qputenv(Heartbeat::variable, QByteArray::number(::dup(listener.senderEnd())));
    listener.letGo();
    {
        const HeartbeatSender sender;
        QVERIFY(!qEnvironmentVariableIsSet(Heartbeat::variable));
        QTest::qWait(200);
        QCOMPARE(silent.count(), 0);
    }
    // It ended, which is not the same as being silent.
    QTest::qWait(500);
    QCOMPARE(silent.count(), 0);
}

void SessionStartTest::silentShell()
{
    HeartbeatListener listener(std::chrono::milliseconds(200));
    QSignalSpy silent(&listener, &HeartbeatListener::silent);
    QVERIFY(silent.wait(2000));
    QCOMPARE(silent.count(), 1);
}

void SessionStartTest::nobodyListens()
{
    const HeartbeatSender without;
    qputenv(Heartbeat::variable, "0");
    const HeartbeatSender wrong;
    qputenv(Heartbeat::variable, "900");
    const HeartbeatSender closed;
    QVERIFY(!qEnvironmentVariableIsSet(Heartbeat::variable));
}

QTEST_GUILESS_MAIN(SessionStartTest)
#include "tst_session_start.moc"
