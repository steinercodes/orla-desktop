#include "lock_appearance.h"
#include "lock_place.h"
#include "own_bus.h"
#include "stored_values.h"

#include <KConfigGroup>
#include <KSharedConfig>

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QGuiApplication>
#include <QJSEngine>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSignalSpy>
#include <QTest>

#include <memory>

using namespace Orla;
using namespace Qt::StringLiterals;

// Spec 0022: what the shell gives to the lock screen.
class LockShellTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void init();
    void writesTheAppearance();
    void waitsForEverything();
    void writesOnlyWhatChanged();
    void keepsTheRestOfTheFile();
    void tellsNothingWhileOpen();
    void tellsWhatThereIs();
    void picturesOfApplications();
    void safeModeWritesNothing();

private:
    [[nodiscard]] QString file() const
    {
        return m_folder->filePath(u"kscreenlockerrc"_s);
    }
    [[nodiscard]] KConfigGroup group(const QStringList &path) const
    {
        const auto config = KSharedConfig::openConfig(file(), KConfig::SimpleConfig);
        config->reparseConfiguration();
        KConfigGroup result = config->group(path.first());
        for (const QString &name : path.sliced(1)) {
            result = result.group(name);
        }
        return result;
    }
    [[nodiscard]] QString look(const char *key) const
    {
        return group({u"Greeter"_s, u"LnF"_s, u"Appearance"_s}).readEntry(key, QString());
    }
    // Another program, such as the lock screen.
    QDBusMessage call(const QString &method, const QVariantList &arguments = {})
    {
        QDBusMessage message = QDBusMessage::createMethodCall(Orla::ownBus().baseService(), u"/org/orla/Lock"_s,
                                                              u"org.orla.Lock"_s, method);
        message.setArguments(arguments);
        const QDBusPendingCall pending = m_other.asyncCall(message);
        QDBusPendingCallWatcher watcher(pending);
        QSignalSpy(&watcher, &QDBusPendingCallWatcher::finished).wait();
        return watcher.reply();
    }

    std::unique_ptr<QTemporaryDir> m_folder;
    QDBusConnection m_other = QDBusConnection::connectToBus(QDBusConnection::SessionBus, u"other"_s);
};

void LockShellTest::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    qputenv("ORLA_COMPOSITOR_CONFIG", m_folder->path().toUtf8());
}

void LockShellTest::writesTheAppearance()
{
    LockAppearance appearance;
    QSignalSpy timeWritten(&appearance, &LockAppearance::timeWritten);
    appearance.setMinutes(5);
    appearance.setValues({{u"Clock"_s, u"hands"_s}, {u"Blur"_s, 12}, {u"HighContrast"_s, true}});
    QVERIFY(timeWritten.wait());
    QCOMPARE(group({u"Daemon"_s}).readEntry("Autolock", false), true);
    QCOMPARE(group({u"Daemon"_s}).readEntry("Timeout", 0), 5);
    QCOMPARE(look("Clock"), u"hands"_s);
    QCOMPARE(look("Blur"), u"12"_s);
    QCOMPARE(look("HighContrast"), u"true"_s);

    // The time stays for when it is on again.
    appearance.setMinutes(0);
    QVERIFY(timeWritten.wait());
    QCOMPARE(group({u"Daemon"_s}).readEntry("Autolock", true), false);
    QCOMPARE(group({u"Daemon"_s}).readEntry("Timeout", 0), 5);
}

void LockShellTest::waitsForEverything()
{
    LockAppearance appearance;
    appearance.setValues({{u"Clock"_s, u"hands"_s}});
    QTest::qWait(100);
    QVERIFY(!QFile::exists(file()));
    appearance.setMinutes(15);
    QTRY_VERIFY(QFile::exists(file()));
}

// The lock reads its whole configuration again when it is told.
void LockShellTest::writesOnlyWhatChanged()
{
    LockAppearance appearance;
    QSignalSpy timeWritten(&appearance, &LockAppearance::timeWritten);
    appearance.setMinutes(15);
    appearance.setValues({{u"Clock"_s, u"hands"_s}});
    QVERIFY(timeWritten.wait());
    appearance.setValues({{u"Clock"_s, u"corner"_s}});
    QTRY_COMPARE(look("Clock"), u"corner"_s);
    // The next session, with the same.
    LockAppearance next;
    const QSignalSpy again(&next, &LockAppearance::timeWritten);
    next.setMinutes(15);
    next.setValues({{u"Clock"_s, u"corner"_s}});
    QTest::qWait(100);
    QCOMPARE(timeWritten.count(), 1);
    QCOMPARE(again.count(), 0);
}

void LockShellTest::keepsTheRestOfTheFile()
{
    QFile written(file());
    QVERIFY(written.open(QIODevice::WriteOnly));
    written.write("[Daemon]\nLockGrace=5\n\n[Greeter]\nTheme=org.orla.shell\n");
    written.close();
    LockAppearance appearance;
    QSignalSpy timeWritten(&appearance, &LockAppearance::timeWritten);
    appearance.setMinutes(1);
    appearance.setValues({{u"Clock"_s, u"center"_s}});
    QVERIFY(timeWritten.wait());
    QCOMPARE(group({u"Daemon"_s}).readEntry("LockGrace", 0), 5);
    QCOMPARE(group({u"Greeter"_s}).readEntry("Theme", QString()), u"org.orla.shell"_s);
}

void LockShellTest::tellsNothingWhileOpen()
{
    LockPlace place;
    const QSignalSpy acted(&place, &LockPlace::acted);
    const QDBusMessage content = call(u"Content"_s);
    QCOMPARE(content.type(), QDBusMessage::ReplyMessage);
    QCOMPARE(content.arguments().value(0).toString(), QString());
    const QDBusMessage refused = call(u"Act"_s, {u"turnOff"_s});
    QCOMPARE(refused.errorName(), u"org.freedesktop.DBus.Error.AccessDenied"_s);
    QCOMPARE(acted.count(), 0);
    // Neither can another program write in it.
    QCOMPARE(call(u"setContent"_s, {QVariantMap()}).type(), QDBusMessage::ErrorMessage);
}

void LockShellTest::tellsWhatThereIs()
{
    LockPlace place;
    const QSignalSpy acted(&place, &LockPlace::acted);
    const QSignalSpy changed(&place, &LockPlace::ContentChanged);
    const QVariantMap content{{u"unread"_s, 2}, {u"actions"_s, QStringList{u"suspend"_s}}};
    place.setContent(content);
    place.setContent(content);
    QCOMPARE(changed.count(), 1);
    const QJsonObject told =
        QJsonDocument::fromJson(call(u"Content"_s).arguments().value(0).toString().toUtf8()).object();
    QCOMPARE(told[u"unread"_s].toInt(), 2);
    QCOMPARE(told[u"actions"_s].toArray(), QJsonArray{u"suspend"_s});
    QCOMPARE(call(u"Act"_s, {u"suspend"_s}).type(), QDBusMessage::ReplyMessage);
    QCOMPARE(acted.count(), 1);
    QCOMPARE(acted.at(0).at(0).toString(), u"suspend"_s);
    // As it comes from QML.
    QJSEngine engine;
    const QJSValue script = engine.evaluate(u"({ actions: ['restart'], next: { title: 'Dentista' }, media: null })"_s);
    place.setContent({{u"actions"_s, QVariant::fromValue(script.property(u"actions"_s))},
                      {u"next"_s, QVariant::fromValue(script.property(u"next"_s))},
                      {u"media"_s, QVariant::fromValue(script.property(u"media"_s))}});
    QCOMPARE(call(u"Content"_s).arguments().value(0).toString(),
             uR"({"actions":["restart"],"media":null,"next":{"title":"Dentista"},"notices":[]})"_s);
    QCOMPARE(changed.count(), 2);
    // It opens.
    place.setContent({});
    QCOMPARE(changed.count(), 3);
    QCOMPARE(call(u"Content"_s).arguments().value(0).toString(), QString());
}

void LockShellTest::picturesOfApplications()
{
    QImage image(48, 48, QImage::Format_ARGB32);
    image.fill(Qt::red);
    const QString icon = m_folder->filePath(u"icon.png"_s);
    QVERIFY(image.save(icon));
    LockPlace place;
    place.setContent({{u"notices"_s, QVariantList{QVariantMap{{u"title"_s, u"a"_s}, {u"icon"_s, icon}},
                                                  QVariantMap{{u"title"_s, u"b"_s}, {u"icon"_s, u"no-such-icon"_s}},
                                                  QVariantMap{{u"title"_s, u"c"_s}, {u"own"_s, u"notices"_s}}}}});
    const QJsonArray notices = QJsonDocument::fromJson(call(u"Content"_s).arguments().value(0).toString().toUtf8())
                                   .object()[u"notices"_s]
                                   .toArray();
    QCOMPARE(notices.size(), 3);
    // Where it is in the computer is not said.
    QVERIFY(!notices[0].toObject().contains(u"icon"_s));
    const QImage told = QImage::fromData(QByteArray::fromBase64(notices[0][u"picture"_s].toString().toLatin1()));
    QCOMPARE(told.pixelColor(told.width() / 2, told.height() / 2), QColor(Qt::red));
    QVERIFY(notices[1][u"picture"_s].toString().isEmpty());
    QCOMPARE(notices[2][u"own"_s].toString(), u"notices"_s);
}

// The last one, because this program does not leave that mode.
void LockShellTest::safeModeWritesNothing()
{
    useDefaultPreferences();
    LockAppearance appearance;
    appearance.setMinutes(15);
    appearance.setValues({{u"Clock"_s, u"hands"_s}});
    QTest::qWait(100);
    QVERIFY(!QFile::exists(file()));
}

QTEST_MAIN(LockShellTest)

#include "tst_lock_shell.moc"
