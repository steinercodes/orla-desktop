#include "account_preferences.h"
#include "accounts.h"
#include "computer_name.h"
#include "fake_system.h"
#include "login_screen.h"
#include "password_change.h"
#include "password_hash.h"

#include <QImage>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include <crypt.h>

#include <memory>

using namespace Qt::StringLiterals;
using namespace Orla;

namespace
{
QDBusConnection bus()
{
    return QDBusConnection::sessionBus();
}

QStringList names(const QList<Account> &accounts)
{
    QStringList result;
    for (const Account &one : accounts) {
        result.append(one.name);
    }
    return result;
}

// The program that talks like the one of the system, with an account that only exists in its directory.
class FakeProgram
{
public:
    FakeProgram()
    {
        QFile::copy(QStringLiteral(ORLA_FAKE_PASSWD), m_folder.filePath(u"program"_s));
        write("onda azul");
    }
    [[nodiscard]] QString as(const QString &behavior) const
    {
        const QString path = m_folder.filePath(behavior);
        QFile::link(m_folder.filePath(u"program"_s), path);
        return path;
    }
    void write(const QByteArray &password) const
    {
        QFile file(m_folder.filePath(u"known"_s));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(password + '\n');
    }
    [[nodiscard]] QByteArray read(const QString &name) const
    {
        QFile file(m_folder.filePath(name));
        return file.open(QIODevice::ReadOnly) ? file.readAll().trimmed() : QByteArray();
    }

private:
    QTemporaryDir m_folder;
};
} // namespace

class TestAccounts : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        // Never the accounts of this computer.
        QVERIFY(!qEnvironmentVariableIsSet("DBUS_SYSTEM_BUS_ADDRESS"));
        QVERIFY(m_runtime.isValid());
        qputenv("XDG_RUNTIME_DIR", m_runtime.path().toUtf8());
    }

    void whoUsesTheComputer()
    {
        QTemporaryDir folder;
        const QString photo = folder.filePath(u"photo.png"_s);
        QVERIFY(QImage(8, 8, QImage::Format_RGB32).save(photo));
        FakeSystem system({u"accounts"_s});
        system.tell({u"accounts"_s, u"add"_s, u"1502"_s, u"bento"_s, u"Bento"_s, photo});
        system.tell({u"accounts"_s, u"add"_s, u"1503"_s, u"ana"_s, u"Ana"_s, u"/nobody/reads/this"_s, u"locked"_s});
        system.tell({u"accounts"_s, u"add"_s, u"973"_s, u"greeter"_s, u"Greeter"_s, QString(), u"system"_s});
        const Accounts accounts(bus(), true);
        QTRY_VERIFY(accounts.isAvailable());
        QCOMPARE(accounts.own().name, u"Visitante"_s);
        QVERIFY(accounts.own().administrator);
        QCOMPARE(names(accounts.others()), QStringList({u"Ana"_s, u"Bento"_s, u"Marina Prado"_s}));
        QCOMPARE(accounts.others()[0].entrance, Accounts::Closed);
        QCOMPARE(accounts.others()[0].picture, QString());
        QCOMPARE(accounts.others()[1].picture, QUrl::fromLocalFile(photo).toString());
        QCOMPARE(accounts.others()[2].entrance, Accounts::WithPassword);

        // Somebody else changes them.
        system.tell({u"accounts"_s, u"remove"_s, u"1502"_s});
        QTRY_COMPARE(names(accounts.others()), QStringList({u"Ana"_s, u"Marina Prado"_s}));
    }

    void withoutTheService()
    {
        const Accounts accounts(bus(), true);
        QTest::qWait(200);
        QVERIFY(!accounts.isAvailable());
        QVERIFY(!accounts.own().login.isEmpty());
        QVERIFY(accounts.others().isEmpty());
    }

    void ownNameAndPicture()
    {
        FakeSystem system({u"accounts"_s});
        Accounts accounts(bus(), true);
        QSignalSpy failures(&accounts, &Accounts::failed);
        QTRY_VERIFY(accounts.isAvailable());
        accounts.setOwnName(u"  Vera:  Maria\n, "_s);
        QCOMPARE(system.read(), QJsonArray({u"accounts"_s, u"name"_s, u"visitante"_s, u"Vera Maria"_s}));
        QTRY_COMPARE(accounts.own().name, u"Vera Maria"_s);

        QVERIFY(QImage(8, 8, QImage::Format_ARGB32).save(Accounts::pictureFile()));
        accounts.setOwnPicture();
        QCOMPARE(system.read(), QJsonArray({u"accounts"_s, u"icon"_s, u"visitante"_s, true}));
        // The service has its own copy now.
        QTRY_VERIFY(!QFile::exists(Accounts::pictureFile()));

        // An empty name changes nothing, and a refusal leaves what there was.
        accounts.setOwnName(u" : "_s);
        system.tell({u"accounts"_s, u"refuse"_s, u"name"_s});
        accounts.setOwnName(u"Outra"_s);
        QCOMPARE(system.read().at(3).toString(), u"Outra"_s);
        QTRY_COMPARE(failures.count(), 1);
        QCOMPARE(failures[0][0].value<Accounts::Problem>(), Accounts::NotAllowed);
        QCOMPARE(accounts.own().name, u"Vera Maria"_s);
    }

    void newAccount()
    {
        FakeSystem system({u"accounts"_s});
        Accounts accounts(bus(), true);
        QSignalSpy failures(&accounts, &Accounts::failed);
        QSignalSpy news(&accounts, &Accounts::added);
        QTRY_VERIFY(accounts.isAvailable());
        const QString password = u"maré cheia 7"_s;
        accounts.add(u"João Vento"_s, u"joao"_s, password);
        QVERIFY(accounts.isBusy());
        QCOMPARE(system.read(), QJsonArray({u"accounts"_s, u"create"_s, u"joao"_s, u"João Vento"_s, 0}));
        const QJsonArray given = system.read();
        QCOMPARE(given.at(2).toString(), u"joao"_s);
        // The password itself never goes through the bus, and the hint, which anybody sees, stays empty.
        const QByteArray hash = given.at(3).toString().toLatin1();
        QVERIFY(hash.startsWith('$') && !hash.contains("cheia"));
        crypt_data data{};
        QCOMPARE(QByteArray(crypt_r(password.toUtf8().constData(), hash.constData(), &data)), hash);
        QCOMPARE(given.at(4).toString(), QString());
        QTRY_COMPARE(news.count(), 1);
        QTRY_COMPARE(names(accounts.others()), QStringList({u"João Vento"_s, u"Marina Prado"_s}));
        QCOMPARE(accounts.others()[0].entrance, Accounts::WithPassword);
        QVERIFY(!accounts.isBusy());

        // It exists, but nobody enters it.
        system.tell({u"accounts"_s, u"fail"_s, u"password"_s});
        accounts.add(u"Lia"_s, u"lia"_s, password);
        QTRY_COMPARE(failures.count(), 1);
        QCOMPARE(failures[0][0].value<Accounts::Problem>(), Accounts::CreatedWithoutPassword);
        QTRY_COMPARE(accounts.others().size(), 3);
        QCOMPARE(accounts.others()[1].entrance, Accounts::Closed);
        system.tell({u"accounts"_s, u"accept"_s});
        accounts.setPassword(accounts.others()[1].id, password);
        QTRY_COMPARE(accounts.others()[1].entrance, Accounts::WithPassword);

        system.tell({u"accounts"_s, u"refuse"_s, u"create"_s});
        accounts.add(u"Rui"_s, u"rui"_s, password);
        QTRY_COMPARE(failures.count(), 2);
        QCOMPARE(failures[1][0].value<Accounts::Problem>(), Accounts::NotAllowed);
        QCOMPARE(accounts.others().size(), 3);
    }

    void removal()
    {
        FakeSystem system({u"accounts"_s});
        Accounts accounts(bus(), true);
        QSignalSpy failures(&accounts, &Accounts::failed);
        QTRY_VERIFY(accounts.isAvailable());
        // Never the one that asks.
        accounts.remove(accounts.own().id, true);
        QCOMPARE(failures.count(), 1);
        accounts.remove(1501, false);
        QCOMPARE(system.read(), QJsonArray({u"accounts"_s, u"delete"_s, 1501, false}));
        QTRY_VERIFY(accounts.others().isEmpty());
    }

    // The window for development shows the accounts of the computer, and changes nothing in them.
    void onlyLooks()
    {
        FakeSystem system({u"accounts"_s, u"hostname"_s});
        Accounts accounts(bus(), false);
        ComputerName computer(bus(), false);
        QSignalSpy failures(&accounts, &Accounts::failed);
        QTRY_VERIFY(accounts.isAvailable());
        accounts.setOwnName(u"Outra"_s);
        accounts.add(u"Rui"_s, u"rui"_s, u"uma senha"_s);
        accounts.remove(1501, true);
        QCOMPARE(failures.count(), 3);
        QTRY_COMPARE(computer.name(), u"Orla de mesa"_s);
        QVERIFY(!computer.isAvailable());
        computer.change(u"Outro"_s);
        QCOMPARE(system.read(300), QJsonArray());
    }

    void namesToEnter_data()
    {
        QTest::addColumn<QString>("name");
        QTest::addColumn<QString>("login");
        QTest::newRow("one") << u"Marília"_s << u"marilia"_s;
        QTest::newRow("two") << u"Ágata D'Ávila"_s << u"agata"_s;
        QTest::newRow("digits first") << u"3º Turno"_s << u"turno"_s;
        QTest::newRow("another alphabet") << u"李小龍"_s << u"user"_s;
        // Of the system itself.
        QTest::newRow("taken") << u"Root da Silva"_s << u"rootdasilva"_s;
        QTest::newRow("taken and alone") << u"Root"_s << u"root2"_s;
        QTest::newRow("long") << u"Abcdefghijklmnopqrstuvwxyzabcdef"_s << u"abcdefghijklmnopqrstuvwx"_s;
    }
    void namesToEnter()
    {
        QFETCH(QString, name);
        QTEST(Accounts::loginFor(name), "login");
    }

    void computerName()
    {
        FakeSystem system({u"hostname"_s});
        ComputerName computer(bus(), true);
        QSignalSpy refusals(&computer, &ComputerName::refused);
        QTRY_VERIFY(computer.isAvailable());
        QCOMPARE(computer.name(), u"Orla de mesa"_s);
        computer.change(u" Barco  "_s);
        QCOMPARE(system.read(), QJsonArray({u"hostname"_s, u"computer"_s, u"Barco"_s, true}));
        QTRY_COMPARE(computer.name(), u"Barco"_s);
        system.tell({u"hostname"_s, u"refuse"_s});
        computer.change(u"Outro"_s);
        QTRY_COMPARE(refusals.count(), 1);
        QCOMPARE(computer.name(), u"Barco"_s);
        // It ends when nobody asks anything, and the name is still that one.
        system.tell({u"hostname"_s, u"stop"_s});
        QTest::qWait(100);
        QCOMPARE(computer.name(), u"Barco"_s);
        QVERIFY(computer.isAvailable());
    }

    void password_data()
    {
        QTest::addColumn<QString>("behavior");
        QTest::addColumn<QString>("present");
        QTest::addColumn<QString>("next");
        QTest::addColumn<PasswordChange::Result>("result");
        const QString known = u"onda azul"_s;
        const QString other = u"vela à vista 9"_s;
        QTest::newRow("changed") << u"passwd"_s << known << other << PasswordChange::Changed;
        QTest::newRow("wrong") << u"passwd"_s << u"onda verde"_s << other << PasswordChange::WrongPassword;
        QTest::newRow("short") << u"passwd"_s << known << u"mar"_s << PasswordChange::TooShort;
        QTest::newRow("the same") << u"passwd"_s << known << known << PasswordChange::TheSame;
        QTest::newRow("simple") << u"strict"_s << known << other << PasswordChange::TooSimple;
        QTest::newRow("too soon") << u"soon"_s << known << other << PasswordChange::TooSoon;
        QTest::newRow("another question") << u"strange"_s << known << other << PasswordChange::Failed;
        QTest::newRow("silence") << u"mute"_s << known << other << PasswordChange::Failed;
        QTest::newRow("a line more") << u"passwd"_s << known << u"duas\nlinhas"_s << PasswordChange::Failed;
        QTest::newRow("no program") << u"away/passwd"_s << known << other << PasswordChange::Failed;
    }
    void password()
    {
        QFETCH(QString, behavior);
        QFETCH(QString, present);
        QFETCH(QString, next);
        QFETCH(PasswordChange::Result, result);
        const FakeProgram program;
        PasswordChange change(program.as(behavior));
        change.setPatience(1500);
        QSignalSpy ends(&change, &PasswordChange::finished);
        change.change(present, next);
        QTRY_COMPARE(ends.count(), 1);
        QCOMPARE(ends[0][0].value<PasswordChange::Result>(), result);
        QVERIFY(!change.isBusy());
        QCOMPARE(QString::fromUtf8(program.read(u"known"_s)),
                 result == PasswordChange::Changed ? next : u"onda azul"_s);
        // Neither in an argument nor in the environment.
        const QByteArray seen = program.read(u"seen"_s);
        QVERIFY(!seen.contains("onda") && !seen.contains("vela"));
        // It can begin again.
        QTest::qWait(50);
        QCOMPARE(ends.count(), 1);
    }

    void hash()
    {
        const QString one = hashOfPassword(u"onda azul"_s);
        QVERIFY(one.startsWith(u'$') && one != hashOfPassword(u"onda azul"_s));
        QCOMPARE(hashOfPassword({}), QString());
    }

    void loginScreen()
    {
        FakeSystem system({u"power"_s, u"gdm"_s, u"lock"_s});
        LoginScreen login(bus(), bus(), true);
        QSignalSpy failures(&login, &LoginScreen::failed);
        QTRY_VERIFY(login.isAvailable());
        // First the lock, and only then somebody else can be there.
        system.tell({u"lock"_s, u"slow"_s, u"300"_s});
        login.open();
        QCOMPARE(system.read(), QJsonArray({u"lock"_s, u"lock"_s}));
        QCOMPARE(system.read(150), QJsonArray());
        QCOMPARE(system.read(), QJsonArray({u"gdm"_s, u"display"_s}));
        QCOMPARE(failures.count(), 0);
        // One that is there already comes back.
        system.tell({u"power"_s, u"greeter"_s});
        login.open();
        QCOMPARE(system.read(), QJsonArray({u"power"_s, u"activate"_s, u"c9"_s}));

        system.tell({u"power"_s, u"no-greeter"_s});
        system.tell({u"gdm"_s, u"refuse"_s});
        login.open();
        QTRY_COMPARE(failures.count(), 1);
    }

    void noLoginScreenWithoutALock()
    {
        FakeSystem system({u"power"_s, u"gdm"_s, u"lock"_s});
        LoginScreen login(bus(), bus(), true);
        QSignalSpy failures(&login, &LoginScreen::failed);
        QTRY_VERIFY(login.isAvailable());
        system.tell({u"lock"_s, u"refuse"_s});
        login.open();
        QTRY_COMPARE(failures.count(), 1);
        // It says nothing at all.
        system.tell({u"lock"_s, u"stop"_s});
        system.tell({u"lock"_s, u"start"_s});
        QTRY_VERIFY(login.isAvailable());
        system.tell({u"lock"_s, u"deaf"_s});
        login.open();
        QTRY_COMPARE_WITH_TIMEOUT(failures.count(), 2, 6000);
        QVERIFY(system.next(u"display"_s).isEmpty());

        system.tell({u"gdm"_s, u"stop"_s});
        QTRY_VERIFY(!login.isAvailable());
        const LoginScreen forbidden(bus(), bus(), false);
        QTest::qWait(100);
        QVERIFY(!forbidden.isAvailable());
    }

    void preferences()
    {
        QTemporaryDir folder;
        const auto open = [&folder] {
            return KSharedConfig::openConfig(folder.filePath(u"orlarc"_s), KConfig::SimpleConfig);
        };
        {
            AccountPreferences preferences(open());
            QCOMPARE(preferences.face(), QString());
            QCOMPARE(preferences.color(), u"mare"_s);
            preferences.setFace(u"fSail"_s);
            preferences.setColor(u"coral"_s);
            preferences.setFace(u"../../etc"_s);
            QCOMPARE(preferences.face(), u"fSail"_s);
        }
        const AccountPreferences again(open());
        QCOMPARE(again.face(), u"fSail"_s);
        QCOMPARE(again.color(), u"coral"_s);
    }

private:
    QTemporaryDir m_runtime;
};

QTEST_GUILESS_MAIN(TestAccounts)
#include "tst_accounts.moc"
