#include "fake_system.h"
#include "permissions.h"

#include <QDBusPendingCall>
#include <QtTest>

#include <unistd.h>

using namespace Orla;
using namespace Qt::StringLiterals;

// Spec 0020, with an invented polkit and an invented conversation about the password. See fake_conversation.cpp:
// nothing here reaches PAM of this computer.
class PermissionsTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void init();
    void cleanup();
    void neverInDevelopment();
    void asks();
    void wrongPassword();
    void tooManyTries();
    void refuses();
    void moreThanAPassword();
    void nothingToWrite_data();
    void nothingToWrite();
    void tellsWhatTheSystemSays();
    void oneAtATime();
    void withdrawn();
    void otherAccount();
    void onlyPolkitAsks();
    void hostileTexts();
    void polkitEnds();

private:
    void ask(const QString &kind, const QStringList &more = {u"Instalar um programa"_s})
    {
        m_system->tell(QStringList{u"permissions"_s, u"ask"_s, kind} + more);
    }
    // What polkit heard about this question.
    [[nodiscard]] QString answerTo(const QString &cookie)
    {
        const QJsonArray answer = m_system->next(u"answer"_s);
        return answer.at(2) == cookie ? answer.at(3).toString() : u"another question"_s;
    }

    std::unique_ptr<FakeSystem> m_system;
    std::unique_ptr<Permissions> m_permissions;
};

void PermissionsTest::init()
{
    m_system = std::make_unique<FakeSystem>(QStringList{u"permissions"_s});
    m_permissions = std::make_unique<Permissions>(QDBusConnection::sessionBus(), true);
    QCOMPARE(m_system->next(u"agent"_s).at(2), u"unix-session"_s);
}

void PermissionsTest::cleanup()
{
    m_permissions.reset();
    m_system.reset();
}

void PermissionsTest::neverInDevelopment()
{
    const Permissions apart(QDBusConnection::sessionBus(), false);
    QVERIFY(m_system->read(300).isEmpty());
}

void PermissionsTest::asks()
{
    const QSignalSpy asked(m_permissions.get(), &Permissions::asked);
    ask(u"usual"_s, {u"Instalar um programa"_s, u"/usr/bin/pacman -S orla"_s});
    QTRY_VERIFY(m_permissions->isAsking());
    QCOMPARE(m_permissions->message(), u"Instalar um programa"_s);
    QCOMPARE(m_permissions->command(), u"/usr/bin/pacman -S orla"_s);
    QCOMPARE(m_permissions->program(), u"fake_system.py"_s);
    QVERIFY(!m_permissions->account().isEmpty());
    QVERIFY(m_permissions->otherAccount().isEmpty());
    QVERIFY(m_permissions->isWriting() && m_permissions->isSecret());
    QVERIFY(m_permissions->prompt().isEmpty()); // The usual one, which Orla has in its own words.
    QCOMPARE(asked.count(), 1);

    m_permissions->answer(u"orla-teste"_s);
    QVERIFY(m_permissions->isChecking());
    QCOMPARE(answerTo(u"usual-1"_s), u"allowed"_s);
    QVERIFY(!m_permissions->isAsking());
    QVERIFY(m_permissions->message().isEmpty());
}

void PermissionsTest::wrongPassword()
{
    QSignalSpy asked(m_permissions.get(), &Permissions::asked);
    const QSignalSpy denied(m_permissions.get(), &Permissions::denied);
    ask(u"usual"_s);
    QVERIFY(asked.wait());
    m_permissions->answer(u"errada"_s);
    m_permissions->answer(u"outra"_s); // Nobody waits for this one.
    QVERIFY(asked.wait());
    QVERIFY(m_permissions->isWrong() && m_permissions->isAsking() && !m_permissions->isChecking());
    m_permissions->answer(u"orla-teste"_s);
    QCOMPARE(answerTo(u"usual-1"_s), u"allowed"_s);
    QVERIFY(!m_permissions->isWrong());
    QCOMPARE(denied.count(), 0);
}

void PermissionsTest::tooManyTries()
{
    QSignalSpy asked(m_permissions.get(), &Permissions::asked);
    const QSignalSpy denied(m_permissions.get(), &Permissions::denied);
    ask(u"usual"_s);
    for (int i = 0; i < Permissions::mostTries; ++i) {
        QVERIFY(asked.wait());
        m_permissions->answer(u"errada"_s);
    }
    QCOMPARE(answerTo(u"usual-1"_s), u"denied"_s);
    QCOMPARE(denied.count(), 1);
    QVERIFY(!m_permissions->isAsking());
    // The next question begins from the start.
    ask(u"usual"_s);
    QVERIFY(asked.wait());
    QVERIFY(!m_permissions->isWrong());
    m_permissions->answer(u"orla-teste"_s);
    QCOMPARE(answerTo(u"usual-2"_s), u"allowed"_s);
}

void PermissionsTest::refuses()
{
    const QSignalSpy denied(m_permissions.get(), &Permissions::denied);
    ask(u"usual"_s);
    QTRY_VERIFY(m_permissions->isAsking());
    m_permissions->refuse();
    QVERIFY(!m_permissions->isAsking());
    QCOMPARE(answerTo(u"usual-1"_s), u"cancelled"_s);
    // Also while the system is at the password.
    ask(u"usual"_s);
    QTRY_VERIFY(m_permissions->isAsking());
    m_permissions->answer(u"orla-teste"_s);
    m_permissions->refuse();
    QCOMPARE(answerTo(u"usual-2"_s), u"cancelled"_s);
    QCOMPARE(denied.count(), 0); // The person knows it.
    m_permissions->refuse();
}

void PermissionsTest::moreThanAPassword()
{
    QSignalSpy asked(m_permissions.get(), &Permissions::asked);
    ask(u"code"_s);
    QVERIFY(asked.wait());
    m_permissions->answer(u"orla-teste"_s);
    QVERIFY(asked.wait());
    QCOMPARE(m_permissions->prompt(), u"Código do celular"_s);
    QVERIFY(!m_permissions->isSecret());
    QVERIFY(!m_permissions->isWrong());
    m_permissions->answer(u"246810"_s);
    QCOMPARE(answerTo(u"code-1"_s), u"allowed"_s);
    QVERIFY(m_permissions->isSecret());
}

void PermissionsTest::nothingToWrite_data()
{
    QTest::addColumn<QString>("kind");
    QTest::addColumn<QString>("result");
    QTest::addColumn<int>("questions");
    QTest::addColumn<int>("denials");
    QTest::newRow("the system asks nothing") << u"open"_s << u"allowed"_s << 0 << 0;
    QTest::newRow("a finger") << u"finger"_s << u"allowed"_s << 1 << 0;
    // Without the three tries, because the person did nothing wrong.
    QTest::newRow("the system cannot ask") << u"broken"_s << u"denied"_s << 0 << 1;
}

void PermissionsTest::nothingToWrite()
{
    QFETCH(const QString, kind);
    QFETCH(const QString, result);
    const QSignalSpy asked(m_permissions.get(), &Permissions::asked);
    const QSignalSpy denied(m_permissions.get(), &Permissions::denied);
    bool written = false;
    connect(m_permissions.get(), &Permissions::changed, this, [&] { written = written || m_permissions->isWriting(); });
    ask(kind);
    QCOMPARE(answerTo(kind + "-1"_L1), result);
    QTEST(static_cast<int>(asked.count()), "questions");
    QTEST(static_cast<int>(denied.count()), "denials");
    QVERIFY(!written);
    QVERIFY(!m_permissions->isAsking());
}

void PermissionsTest::tellsWhatTheSystemSays()
{
    ask(u"locked"_s);
    QTRY_VERIFY(m_permissions->isWriting());
    QCOMPARE(m_permissions->news(), u"A conta espera 10 minutos depois de muitas senhas erradas"_s);
    m_permissions->refuse();
    QVERIFY(m_permissions->news().isEmpty());
}

void PermissionsTest::oneAtATime()
{
    QSignalSpy asked(m_permissions.get(), &Permissions::asked);
    ask(u"usual"_s, {u"A primeira"_s});
    ask(u"usual"_s, {u"A segunda"_s});
    QVERIFY(asked.wait());
    QTest::qWait(200);
    QCOMPARE(m_permissions->message(), u"A primeira"_s);
    m_permissions->answer(u"orla-teste"_s);
    QCOMPARE(answerTo(u"usual-1"_s), u"allowed"_s);
    QTRY_COMPARE(m_permissions->message(), u"A segunda"_s);
    QTRY_VERIFY(m_permissions->isAsking());
    m_permissions->refuse();
    QCOMPARE(answerTo(u"usual-2"_s), u"cancelled"_s);

    // A program that never stops asking cannot keep the person there.
    for (qsizetype i = 0; i <= Permissions::mostWaiting; ++i) {
        ask(u"usual"_s);
    }
    QCOMPARE(answerTo(u"usual-13"_s), u"org.freedesktop.PolicyKit1.Error.Failed"_s);
}

void PermissionsTest::withdrawn()
{
    ask(u"usual"_s, {u"A primeira"_s});
    ask(u"usual"_s, {u"A segunda"_s});
    ask(u"usual"_s, {u"A terceira"_s});
    QTRY_VERIFY(m_permissions->isAsking());
    m_system->tell({u"permissions"_s, u"withdraw"_s, u"usual-2"_s});
    QCOMPARE(answerTo(u"usual-2"_s), u"cancelled"_s);
    QCOMPARE(m_permissions->message(), u"A primeira"_s);
    m_system->tell({u"permissions"_s, u"withdraw"_s, u"usual-1"_s});
    QCOMPARE(answerTo(u"usual-1"_s), u"cancelled"_s);
    QTRY_COMPARE(m_permissions->message(), u"A terceira"_s);
    m_system->tell({u"permissions"_s, u"withdraw"_s, u"usual-9"_s}); // Never asked.
    QTRY_VERIFY(m_permissions->isAsking());
}

void PermissionsTest::otherAccount()
{
    m_system->tell({u"permissions"_s, u"accounts"_s, u"0"_s, QString::number(getuid())});
    QSignalSpy asked(m_permissions.get(), &Permissions::asked);
    ask(u"usual"_s);
    QVERIFY(asked.wait());
    // The own one first.
    const QString own = m_permissions->account();
    QCOMPARE(m_permissions->otherAccount(), u"Administrator of the system"_s);
    m_permissions->useOtherAccount();
    QVERIFY(asked.wait());
    QCOMPARE(m_permissions->account(), u"Administrator of the system"_s);
    QCOMPARE(m_permissions->otherAccount(), own);
    m_permissions->answer(u"orla-teste"_s);
    QCOMPARE(answerTo(u"usual-1"_s), u"allowed"_s);
}

void PermissionsTest::onlyPolkitAsks()
{
    const QDBusConnection other = QDBusConnection::connectToBus(QDBusConnection::SessionBus, u"other"_s);
    QDBusMessage call =
        QDBusMessage::createMethodCall(QDBusConnection::sessionBus().baseService(), u"/org/orla/PermissionAgent"_s,
                                       u"org.freedesktop.PolicyKit1.AuthenticationAgent"_s, u"BeginAuthentication"_s);
    const PermissionIdentity person{.kind = u"unix-user"_s, .details = {{u"uid"_s, getuid()}}};
    call << u"org.orla.false"_s << u"Diga a senha"_s << QString() << QVariant::fromValue(PermissionDetails())
         << u"usual-1"_s << QVariant::fromValue(QList<PermissionIdentity>{person});
    const QDBusPendingCall answer = other.asyncCall(call);
    QTRY_VERIFY(answer.isFinished());
    QCOMPARE(answer.error().type(), QDBusError::AccessDenied);
    QVERIFY(!m_permissions->isAsking());
    QDBusConnection::disconnectFromBus(u"other"_s);
}

void PermissionsTest::hostileTexts()
{
    ask(u"usual"_s, {u"<b>Tudo</b>\u202E certo "_s + QString(5000, u'x'), QString(5000, u'y')});
    QTRY_VERIFY(m_permissions->isAsking());
    QVERIFY(m_permissions->message().startsWith("<b>Tudo</b> certo"_L1)); // As it is, and never as marks.
    QVERIFY(m_permissions->message().size() <= 300);
    QVERIFY(m_permissions->command().size() <= 200);
}

void PermissionsTest::polkitEnds()
{
    ask(u"usual"_s);
    QTRY_VERIFY(m_permissions->isAsking());
    m_system->tell({u"permissions"_s, u"stop"_s});
    QTRY_VERIFY(!m_permissions->isAsking());
    m_permissions->answer(u"orla-teste"_s);
    m_system->tell({u"permissions"_s, u"start"_s});
    QVERIFY(!m_system->next(u"agent"_s).isEmpty());
    ask(u"usual"_s);
    QTRY_VERIFY(m_permissions->isAsking());
}

QTEST_GUILESS_MAIN(PermissionsTest)
#include "tst_permissions.moc"
