#include "login_conversation.h"
#include "session_list.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocalServer>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include <cstring>

using namespace Qt::StringLiterals;
using namespace Orla;

namespace
{
QByteArray framed(const QByteArray &text, quint32 size)
{
    QByteArray result(sizeof(size), Qt::Uninitialized);
    std::memcpy(result.data(), &size, sizeof(size));
    return result + text;
}

QByteArray framed(const QByteArray &text)
{
    return framed(text, static_cast<quint32>(text.size()));
}

// The other end of the socket. It says exactly what the test wants, also what greetd would never say.
class Peer
{
public:
    Peer()
    {
        m_server.listen(m_folder.filePath(u"greetd.sock"_s));
    }
    [[nodiscard]] QString address() const
    {
        return m_server.fullServerName();
    }
    void write(const QByteArray &bytes)
    {
        QTRY_VERIFY(socket() != nullptr);
        m_socket->write(bytes);
        m_socket->flush();
    }
    void say(const QJsonObject &message)
    {
        write(framed(QJsonDocument(message).toJson(QJsonDocument::Compact)));
    }
    void ask(const QString &kind, const QString &text)
    {
        say({{u"type"_s, u"auth_message"_s}, {u"auth_message_type"_s, kind}, {u"auth_message"_s, text}});
    }
    void agree()
    {
        say({{u"type"_s, u"success"_s}});
    }
    void refuse(const QString &kind)
    {
        say({{u"type"_s, u"error"_s}, {u"error_type"_s, kind}, {u"description"_s, u"no"_s}});
    }
    // The next request, or an empty one after a while.
    QJsonObject read(int patience = 3000)
    {
        quint32 size = 0;
        const bool came = QTest::qWaitFor(
            [&] {
                if (socket() == nullptr) {
                    return false;
                }
                m_heard += m_socket->readAll();
                if (m_heard.size() < qsizetype{sizeof(size)}) {
                    return false;
                }
                std::memcpy(&size, m_heard.constData(), sizeof(size));
                return m_heard.size() >= qsizetype{sizeof(size)} + size;
            },
            patience);
        if (!came) {
            return {};
        }
        const QJsonObject message = QJsonDocument::fromJson(m_heard.sliced(sizeof(size), size)).object();
        m_heard.remove(0, qsizetype{sizeof(size)} + size);
        return message;
    }
    QString next()
    {
        return read()[u"type"_s].toString();
    }
    void leave()
    {
        m_socket->abort();
    }

private:
    QLocalSocket *socket()
    {
        if (m_socket == nullptr && m_server.hasPendingConnections()) {
            m_socket = m_server.nextPendingConnection();
        }
        return m_socket;
    }

    QTemporaryDir m_folder;
    QLocalServer m_server;
    QLocalSocket *m_socket = nullptr;
    QByteArray m_heard;
};

void write(const QString &path, const QByteArray &text)
{
    QVERIFY(QDir().mkpath(QFileInfo(path).path()));
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(text);
}
} // namespace

class TestLogin : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void enters()
    {
        Peer greetd;
        LoginConversation login(greetd.address());
        const QSignalSpy secrets(&login, &LoginConversation::promptForSecretChanged);
        const QSignalSpy successes(&login, &LoginConversation::succeeded);
        const QSignalSpy entrances(&login, &LoginConversation::entered);
        login.startAuthenticating(); // Nobody was chosen.
        login.setUser(u"marina"_s);
        login.startAuthenticating();
        QCOMPARE(greetd.read(), QJsonObject({{u"type"_s, u"create_session"_s}, {u"username"_s, u"marina"_s}}));
        // What the system says is not a question, and still wants an answer.
        greetd.ask(u"info"_s, u"  Last login:\n yesterday "_s);
        QCOMPARE(greetd.read(), QJsonObject({{u"type"_s, u"post_auth_message_response"_s}}));
        QCOMPARE(login.infoMessage(), u"Last login: yesterday"_s);
        greetd.ask(u"secret"_s, u"Password: "_s);
        QTRY_COMPARE(secrets.count(), 1);
        login.startAuthenticating(); // It already began.
        login.respond(u"farol 42"_s);
        login.respond(u"farol 42"_s); // Only one answer for each question.
        QCOMPARE(greetd.read(),
                 QJsonObject({{u"type"_s, u"post_auth_message_response"_s}, {u"response"_s, u"farol 42"_s}}));
        greetd.ask(u"visible"_s, u"Code: "_s);
        QTRY_COMPARE(login.prompt(), u"Code:"_s);
        login.respond(QString());
        QCOMPARE(greetd.read()[u"response"_s].toString(u"none"_s), QString());
        greetd.agree();
        QTRY_COMPARE(successes.count(), 1);
        login.enter({u"/usr/bin/orla-start"_s}, {u"XDG_SESSION_TYPE=wayland"_s});
        QCOMPARE(greetd.read(), QJsonObject({{u"type"_s, u"start_session"_s},
                                             {u"cmd"_s, QJsonArray{u"/usr/bin/orla-start"_s}},
                                             {u"env"_s, QJsonArray{u"XDG_SESSION_TYPE=wayland"_s}}}));
        QCOMPARE(entrances.count(), 0);
        greetd.agree();
        QTRY_COMPARE(entrances.count(), 1);
    }

    void wrongPassword()
    {
        Peer greetd;
        LoginConversation login(greetd.address());
        const QSignalSpy failures(&login, &LoginConversation::failed);
        login.setUser(u"marina"_s);
        login.startAuthenticating();
        QCOMPARE(greetd.next(), u"create_session"_s);
        greetd.ask(u"secret"_s, u"Password: "_s);
        QTRY_COMPARE(login.promptForSecret(), u"Password:"_s);
        login.respond(u"no"_s);
        QCOMPARE(greetd.next(), u"post_auth_message_response"_s);
        greetd.refuse(u"auth_error"_s);
        // The next try needs the end of this one.
        QCOMPARE(greetd.next(), u"cancel_session"_s);
        login.startAuthenticating();
        QCOMPARE(failures.count(), 0);
        QCOMPARE(greetd.read(200), QJsonObject());
        greetd.agree();
        QTRY_COMPARE(failures.count(), 1);
        QCOMPARE(greetd.next(), u"create_session"_s);
    }

    void changesAccount()
    {
        Peer greetd;
        LoginConversation login(greetd.address());
        const QSignalSpy failures(&login, &LoginConversation::failed);
        const QSignalSpy questions(&login, &LoginConversation::promptForSecretChanged);
        login.setUser(u"marina"_s);
        login.startAuthenticating();
        QCOMPARE(greetd.next(), u"create_session"_s);
        // Before greetd answered anything about the first one.
        login.setUser(u"visitante"_s);
        login.startAuthenticating();
        greetd.ask(u"secret"_s, u"Password: "_s);
        QCOMPARE(greetd.next(), u"cancel_session"_s);
        greetd.agree();
        QCOMPARE(greetd.read()[u"username"_s].toString(), u"visitante"_s);
        // The question of the other one never appeared, and leaving is not a failure.
        QCOMPARE(questions.count(), 0);
        QCOMPARE(failures.count(), 0);
        greetd.ask(u"secret"_s, u"Password: "_s);
        QTRY_COMPARE(questions.count(), 1);
        login.stopAuthenticating();
        QCOMPARE(greetd.next(), u"cancel_session"_s);
        login.respond(u"late"_s);
        greetd.agree();
        QCOMPARE(greetd.read(200), QJsonObject());
    }

    // greetd is still busy with the password of the other one.
    void changesAccountWhileItIsChecked()
    {
        Peer greetd;
        LoginConversation login(greetd.address());
        const QSignalSpy successes(&login, &LoginConversation::succeeded);
        const QSignalSpy failures(&login, &LoginConversation::failed);
        login.setUser(u"marina"_s);
        login.startAuthenticating();
        QCOMPARE(greetd.next(), u"create_session"_s);
        greetd.ask(u"secret"_s, u"Password: "_s);
        QTRY_VERIFY(!login.promptForSecret().isEmpty());
        login.respond(u"onda azul"_s);
        QCOMPARE(greetd.next(), u"post_auth_message_response"_s);
        login.setUser(u"visitante"_s);
        login.startAuthenticating();
        greetd.agree(); // It was right, and still nobody enters with it.
        QCOMPARE(greetd.next(), u"cancel_session"_s);
        greetd.agree();
        QCOMPARE(greetd.read()[u"username"_s].toString(), u"visitante"_s);
        QCOMPARE(successes.count(), 0);
        QCOMPARE(failures.count(), 0);
    }

    void asksWhoItIs()
    {
        Peer greetd;
        LoginConversation login(greetd.address());
        const QSignalSpy questions(&login, &LoginConversation::promptChanged);
        const QSignalSpy failures(&login, &LoginConversation::failed);
        login.setProperty("nameQuestion", u"Who?"_s);
        QTRY_VERIFY((login.startAuthenticating(), questions.count() == 1));
        QCOMPARE(login.prompt(), u"Who?"_s);
        login.respond(u"  "_s);
        QCOMPARE(failures.count(), 1);
        login.startAuthenticating();
        login.respond(u" marina "_s);
        QCOMPARE(greetd.read()[u"username"_s].toString(), u"marina"_s);
        QCOMPARE(login.name(), u"marina"_s);
        greetd.ask(u"secret"_s, u"Password: "_s);
        QTRY_COMPARE(login.promptForSecret(), u"Password:"_s);
        // The accounts came in the meantime.
        login.setUser(u"visitante"_s);
        login.startAuthenticating();
        QCOMPARE(greetd.next(), u"cancel_session"_s);
        greetd.agree();
        QCOMPARE(greetd.read()[u"username"_s].toString(), u"visitante"_s);
    }

    void sessionThatDoesNotBegin()
    {
        Peer greetd;
        LoginConversation login(greetd.address());
        login.setProperty("refusal", u"Another one"_s);
        const QSignalSpy refusals(&login, &LoginConversation::refused);
        const QSignalSpy failures(&login, &LoginConversation::failed);
        login.setUser(u"marina"_s);
        login.enter({u"anything"_s}, {}); // Nobody proved anything.
        QCOMPARE(refusals.count(), 1);
        login.startAuthenticating();
        QCOMPARE(greetd.next(), u"create_session"_s);
        greetd.agree(); // An account without a password.
        QTest::qWait(50);
        login.enter({u"away"_s}, {});
        QCOMPARE(greetd.next(), u"start_session"_s);
        greetd.refuse(u"error"_s);
        QCOMPARE(greetd.next(), u"cancel_session"_s);
        QCOMPARE(refusals.count(), 2);
        QCOMPARE(login.errorMessage(), u"Another one"_s);
        greetd.agree();
        QTRY_COMPARE(failures.count(), 1);
    }

    void strangeWords_data()
    {
        QTest::addColumn<QByteArray>("bytes");
        QTest::newRow("not an object") << framed("[1]");
        QTest::newRow("not JSON") << framed("{");
        QTest::newRow("nothing") << framed("");
        QTest::newRow("too long") << framed("", GreetdClient::longest + 1);
    }
    void strangeWords()
    {
        QFETCH(QByteArray, bytes);
        Peer greetd;
        LoginConversation login(greetd.address());
        const QSignalSpy ends(&login, &LoginConversation::broken);
        login.setUser(u"marina"_s);
        login.startAuthenticating();
        greetd.write(bytes);
        QTRY_COMPARE(ends.count(), 1);
    }

    void inPieces()
    {
        Peer greetd;
        LoginConversation login(greetd.address());
        login.setUser(u"marina"_s);
        login.startAuthenticating();
        QCOMPARE(greetd.next(), u"create_session"_s);
        const QByteArray whole =
            framed(R"({"type":"auth_message","auth_message_type":"visible","auth_message":"Token"})");
        for (const char byte : whole) {
            greetd.write(QByteArray(1, byte));
            QTest::qWait(1);
        }
        QTRY_COMPARE(login.prompt(), u"Token"_s);
        // A word that this program does not know ends the attempt, and not the program.
        login.respond(u"1"_s);
        QCOMPARE(greetd.next(), u"post_auth_message_response"_s);
        greetd.say({{u"type"_s, u"something"_s}});
        QCOMPARE(greetd.next(), u"cancel_session"_s);
    }

    void nobodyThere()
    {
        const LoginConversation without((QString()));
        const LoginConversation away(u"/nowhere/greetd.sock"_s);
        const QSignalSpy ends(&away, &LoginConversation::broken);
        QTRY_VERIFY(ends.count() <= 1);
        Peer greetd;
        const LoginConversation login(greetd.address());
        const QSignalSpy end(&login, &LoginConversation::broken);
        greetd.write({});
        greetd.leave();
        QTRY_COMPARE(end.count(), 1);
    }

    void sessions()
    {
        QTemporaryDir folder;
        const QString own = folder.filePath(u"own"_s);
        const QString system = folder.filePath(u"system"_s);
        write(system + u"/orla.desktop"_s, "[Desktop Entry]\nName=Orla\nExec=/usr/bin/orla-start\nDesktopNames=Orla\n");
        write(system + u"/gnome.desktop"_s, "[Desktop Entry]\nName=GNOME\nName[pt_BR]=GNOME\nExec=env A=\"b c\" "
                                            "gnome-session %U\nDesktopNames=GNOME;Other;\n");
        write(system + u"/gone.desktop"_s, "[Desktop Entry]\nName=Gone\nExec=gone\nTryExec=/nowhere/gone\n");
        write(system + u"/empty.desktop"_s, "[Desktop Entry]\nName=Empty\n");
        write(system + u"/shell.desktop"_s, "[Desktop Entry]\nName=Shell\nExec=a; b\n");
        write(system + u"/hidden.desktop"_s, "[Desktop Entry]\nName=Hidden\nExec=hidden\n");
        write(own + u"/hidden.desktop"_s, "[Desktop Entry]\nName=Hidden\nExec=hidden\nHidden=true\n");
        const QList<LoginSession> found = installedSessions({own, system, folder.filePath(u"away"_s)});
        QCOMPARE(found.size(), 2);
        QCOMPARE(found[0].name, u"GNOME"_s);
        QCOMPARE(found[0].command, QStringList({u"env"_s, u"A=b c"_s, u"gnome-session"_s}));
        QCOMPARE(found[0].environment, QStringList({u"XDG_SESSION_TYPE=wayland"_s, u"XDG_SESSION_DESKTOP=gnome"_s,
                                                    u"DESKTOP_SESSION=gnome"_s, u"XDG_CURRENT_DESKTOP=GNOME:Other"_s}));

        const QString memory = folder.filePath(u"memory"_s);
        {
            LoginChoices choices(found, memory);
            QCOMPARE(choices.lastUser(), QString());
            QCOMPARE(choices.sessionOf(u"marina"_s), u"orla"_s);
            QCOMPARE(choices.commandOf(u"nothing"_s), QStringList());
            choices.remember(u"marina"_s, u"gnome"_s);
        }
        const LoginChoices again(found, memory);
        QCOMPARE(again.lastUser(), u"marina"_s);
        QCOMPARE(again.sessionOf(u"marina"_s), u"gnome"_s);
        QCOMPARE(again.sessionOf(u"visitante"_s), u"orla"_s);
        // The one of the last time was removed.
        const LoginChoices fewer({found[1]}, memory);
        QCOMPARE(fewer.sessionOf(u"marina"_s), u"orla"_s);
        QCOMPARE(LoginChoices({}, memory).sessionOf(u"marina"_s), QString());
        // The next time does not remember it, and this one goes on.
        QTest::ignoreMessage(QtWarningMsg, QRegularExpression(u".*"_s));
        LoginChoices(found, u"/nowhere/memory"_s).remember(u"marina"_s, u"gnome"_s);
    }
};

QTEST_GUILESS_MAIN(TestLogin)
#include "tst_login.moc"
