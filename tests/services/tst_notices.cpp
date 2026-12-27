#include "notice_text.h"
#include "notices.h"

#include <QDBusArgument>
#include <QDBusConnectionInterface>
#include <QDBusMetaType>
#include <QDBusReply>
#include <QProcess>
#include <QtTest>

#include <memory>

using namespace Orla;
using namespace Qt::StringLiterals;
using namespace std::chrono_literals;

namespace
{
constexpr auto service = "org.freedesktop.Notifications"_L1;
constexpr auto path = "/org/freedesktop/Notifications"_L1;

// The picture of the standard.
struct PictureData {
    int width = 0;
    int height = 0;
    int row = 0;
    bool transparent = false;
    int bits = 8;
    int colors = 3;
    QByteArray bytes{};
};
QDBusArgument &operator<<(QDBusArgument &argument, const PictureData &data)
{
    argument.beginStructure();
    argument << data.width << data.height << data.row << data.transparent << data.bits << data.colors << data.bytes;
    argument.endStructure();
    return argument;
}
const QDBusArgument &operator>>(const QDBusArgument &argument, PictureData &data)
{
    argument.beginStructure();
    argument >> data.width >> data.height >> data.row >> data.transparent >> data.bits >> data.colors >> data.bytes;
    argument.endStructure();
    return argument; // As Qt declares it. NOLINT(bugprone-return-const-ref-from-parameter)
}
} // namespace
Q_DECLARE_METATYPE(PictureData)

// A program with a connection of its own, as any other of the session.
class Program : public QObject
{
    Q_OBJECT

public:
    explicit Program(const QString &name)
        : m_name(name), m_bus(QDBusConnection::connectToBus(QDBusConnection::SessionBus, name))
    {
        m_bus.connect(service, path, service, u"ActionInvoked"_s, this, SLOT(acted(uint, QString)));
        m_bus.connect(service, path, service, u"ActivationToken"_s, this, SLOT(gotToken(uint, QString)));
        m_bus.connect(service, path, service, u"NotificationClosed"_s, this, SLOT(ended(uint, uint)));
    }
    ~Program() override
    {
        leave();
    }
    Q_DISABLE_COPY_MOVE(Program)

    struct Call {
        QString title{};
        QString body{};
        QStringList actions{};
        QVariantMap hints{};
        uint replaced = 0;
        int timeout = -1;
        QString icon{};
        QString name{};
    };
    uint send(const Call &call)
    {
        QDBusMessage message = QDBusMessage::createMethodCall(service, path, service, u"Notify"_s);
        message << (call.name.isEmpty() ? m_name : call.name) << call.replaced << call.icon << call.title << call.body
                << call.actions << call.hints << call.timeout;
        // Without stopping this thread, where the server is too.
        const QDBusPendingReply<uint> reply = m_bus.asyncCall(message);
        return QTest::qWaitFor([&reply] { return reply.isFinished(); }) && !reply.isError() ? reply.value() : 0;
    }
    QDBusMessage call(const QString &method, const QVariantList &arguments = {})
    {
        QDBusMessage message = QDBusMessage::createMethodCall(service, path, service, method);
        message.setArguments(arguments);
        const QDBusPendingCall reply = m_bus.asyncCall(message);
        (void)QTest::qWaitFor([&reply] { return reply.isFinished(); });
        return reply.reply();
    }
    void leave()
    {
        QDBusConnection::disconnectFromBus(m_name);
    }
    [[nodiscard]] QDBusConnection &bus()
    {
        return m_bus;
    }

    QStringList told{};

private Q_SLOTS:
    void acted(uint number, const QString &action)
    {
        told.append(u"action %1 %2"_s.arg(number).arg(action));
    }
    void gotToken(uint number, const QString &token)
    {
        told.append(u"token %1 %2"_s.arg(number).arg(token));
    }
    void ended(uint number, uint reason)
    {
        told.append(u"closed %1 %2"_s.arg(number).arg(reason));
    }

private:
    QString m_name;
    QDBusConnection m_bus;
};

class NoticesTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase();
    void init();
    void cleanup();

    void plainText_data();
    void plainText();
    void theStandard();
    void ofNotifySend();
    void actions();
    void residentOne();
    void replaces();
    void withdraws();
    void leavesTheScreen();
    void staysWhileHeld();
    void urgentOne();
    void mostOnTheScreen();
    void passingOne();
    void onlyInTheList();
    void forTheLockScreen();
    void quiet();
    void mutedSender();
    void manySenders();
    void whoSent();
    void programThatEnds();
    void pictures();
    void strangePictures_data();
    void strangePictures();
    void readAndRemove();
    void history();
    void damagedHistory_data();
    void damagedHistory();
    void many();
    void fromOrla();
    void anotherServer();

private:
    void open(bool keeps = false);
    [[nodiscard]] QStringList titles() const;
    [[nodiscard]] QStringList cards() const;
    [[nodiscard]] Notice notice(const QString &title) const;

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<NoticePreferences> m_preferences;
    std::unique_ptr<Notices> m_notices;
    std::unique_ptr<QSignalSpy> m_appeared;
};

void NoticesTest::initTestCase()
{
    qDBusRegisterMetaType<PictureData>();
}

void NoticesTest::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    const auto config = KSharedConfig::openConfig(u"orla-notices-testrc"_s, KConfig::SimpleConfig);
    config->deleteGroup(u"Notices"_s);
    m_preferences = std::make_unique<NoticePreferences>(config);
    open();
}

void NoticesTest::cleanup()
{
    m_appeared.reset();
    m_notices.reset();
    m_preferences.reset();
}

void NoticesTest::open(bool keeps)
{
    m_appeared.reset();
    m_notices.reset();
    m_notices = std::make_unique<Notices>(QDBusConnection::sessionBus(), m_preferences.get(),
                                          keeps ? m_folder->filePath(u"state/notices.json"_s) : QString());
    m_appeared = std::make_unique<QSignalSpy>(m_notices.get(), &Notices::appeared);
    QVERIFY(m_notices->isServing());
}

QStringList NoticesTest::titles() const
{
    QStringList titles;
    for (const Notice &notice : m_notices->all()->items()) {
        titles.append(notice.title);
    }
    return titles;
}

// The newest first, as in the list.
QStringList NoticesTest::cards() const
{
    QStringList titles;
    for (const Notice &notice : m_notices->cards()->items()) {
        titles.prepend(notice.title);
    }
    return titles;
}

Notice NoticesTest::notice(const QString &title) const
{
    for (const auto *model : {m_notices->all(), m_notices->cards()}) {
        for (const Notice &notice : model->items()) {
            if (notice.title == title) {
                return notice;
            }
        }
    }
    return {};
}

void NoticesTest::plainText_data()
{
    QTest::addColumn<QString>("sent");
    QTest::addColumn<QString>("shown");
    QTest::newRow("plain") << u"Sua cópia terminou."_s << u"Sua cópia terminou."_s;
    QTest::newRow("marks") << u"<b>Ana</b> <i>enviou</i> <u>algo</u>"_s << u"Ana enviou algo"_s;
    QTest::newRow("address") << u"Veja <a href=\"https://example.org/?a=1&amp;b=2\">aqui</a>"_s << u"Veja aqui"_s;
    QTest::newRow("picture") << u"<img src=\"https://example.org/x.png\" alt=\"x\"/>Oi"_s << u"Oi"_s;
    QTest::newRow("names") << u"1 &lt; 2 &amp;&amp; 3 &gt; 2 &quot;sim&quot; &apos;ok&apos;"_s
                           << u"1 < 2 && 3 > 2 \"sim\" 'ok'"_s;
    // What the person wrote, and not marks.
    QTest::newRow("comparison") << u"a < b e c > d"_s << u"a < b e c > d"_s;
    QTest::newRow("code") << u"use <script> e <bola>"_s << u"use <script> e <bola>"_s;
    // Taken away only once, so nothing can be hidden in another one.
    QTest::newRow("escaped twice") << u"&amp;lt;b&amp;gt;"_s << u"&lt;b&gt;"_s;
    QTest::newRow("lines") << u"um<br>dois<br/>três\r\nquatro\n\n\n cinco"_s << u"um\ndois\ntrês\nquatro\ncinco"_s;
    QTest::newRow("control") << u"a\u0007b\u001B[31mc\u202Ed\u2066e"_s << u"ab[31mcde"_s;
    QTest::newRow("empty") << QString() << QString();
    QTest::newRow("only marks") << u"<b></b>"_s << QString();
    QTest::newRow("long") << QString(50, u'x') << QString(19, u'x') + u'…';
}

void NoticesTest::plainText()
{
    QFETCH(QString, sent);
    QFETCH(QString, shown);
    QCOMPARE(plainNotice(sent, shown.endsWith(u'…') ? 20 : 200), shown);
}

void NoticesTest::theStandard()
{
    Program program(u"Correio"_s);
    const QStringList can = program.call(u"GetCapabilities"_s).arguments().value(0).toStringList();
    QCOMPARE(can, QStringList({u"actions"_s, u"body"_s, u"icon-static"_s, u"persistence"_s, u"sound"_s}));
    const QVariantList server = program.call(u"GetServerInformation"_s).arguments();
    QCOMPARE(server.size(), 4);
    QCOMPARE(server[0].toString(), u"Orla"_s);
    QCOMPARE(server[3].toString(), u"1.2"_s);

    const uint first = program.send({.title = u"Mensagem\nde Ana"_s, .body = u"Vamos <b>hoje</b>?"_s});
    const uint second = program.send({.title = u"Outra"_s});
    QVERIFY(first > 0 && second > first);
    QCOMPARE(titles(), QStringList({u"Outra"_s, u"Mensagem de Ana"_s}));
    // Marks are only for the text.
    program.send({.title = u"Lista<b> &amp; <i>"_s, .replaced = second});
    QCOMPARE(titles().first(), u"Lista<b> &amp; <i>"_s);
    program.send({.title = u"Outra"_s, .replaced = second});
    QCOMPARE(cards(), titles());
    const Notice shown = notice(u"Mensagem de Ana"_s);
    QCOMPARE(shown.body, u"Vamos hoje?"_s);
    QCOMPARE(shown.name, u"Correio"_s);
    QCOMPARE(shown.sender, u"name:Correio"_s);
    QVERIFY(!shown.read && !shown.urgent && qAbs(shown.at.secsTo(QDateTime::currentDateTime())) < 5);
    QCOMPARE(m_notices->unread(), 2);
    QCOMPARE(m_appeared->count(), 2);
    // Without a title there is still something to read.
    program.send({.body = u"Só texto"_s});
    QCOMPARE(titles().first(), u"Correio"_s);
}

// What the scripts of the person use.
void NoticesTest::ofNotifySend()
{
    QProcess sender;
    sender.start(u"notify-send"_s, {u"--app-name=Cópia"_s, u"--urgency=low"_s, u"--action=ver=Ver"_s,
                                    u"--action=default=Abrir"_s, u"Cópia pronta"_s, u"Em <i>Documentos</i>"_s});
    QTRY_COMPARE(titles(), QStringList{u"Cópia pronta"_s});
    const Notice shown = notice(u"Cópia pronta"_s);
    QCOMPARE(shown.body, u"Em Documentos"_s);
    QCOMPARE(shown.actions, QList<NoticeAction>({{.id = u"ver"_s, .name = u"Ver"_s}}));
    m_notices->choose(shown.id, u"ver"_s);
    QVERIFY(QTest::qWaitFor([&sender] { return sender.state() == QProcess::NotRunning; }));
    QCOMPARE(sender.readAllStandardOutput().trimmed(), "ver");
    QCOMPARE(titles(), QStringList{u"Cópia pronta"_s});
    QVERIFY(notice(u"Cópia pronta"_s).read);
}

void NoticesTest::actions()
{
    Program program(u"Correio"_s);
    Program other(u"Curioso"_s);
    const uint number = program.send(
        {.title = u"Mensagem"_s,
         .actions = {u"default"_s, u""_s, u"reply"_s, u"<b>Responder</b>"_s, u"no name"_s, u""_s, u"odd"_s}});
    const Notice shown = notice(u"Mensagem"_s);
    QCOMPARE(shown.actions, QList<NoticeAction>({{.id = u"reply"_s, .name = u"<b>Responder</b>"_s}}));
    // Only what it offered.
    m_notices->choose(shown.id, u"delete"_s, u"token"_s);
    m_notices->choose(u"nobody"_s, u"reply"_s);
    QVERIFY(m_notices->open(shown.id, u"abc"_s));
    QTRY_COMPARE(program.told, QStringList({u"token %1 abc"_s.arg(number), u"action %1 default"_s.arg(number),
                                            u"closed %1 2"_s.arg(number)}));
    // Nobody else learns what the person does.
    QTest::qWait(50);
    QVERIFY(other.told.isEmpty());
    // It is in the list, as something that was read, without what does nothing any more.
    QCOMPARE(titles(), QStringList{u"Mensagem"_s});
    QVERIFY(cards().isEmpty() && notice(u"Mensagem"_s).read && notice(u"Mensagem"_s).actions.isEmpty());
    // Then only its application can be opened.
    QVERIFY(!m_notices->open(shown.id));
    QCOMPARE(program.told.size(), 3);
    // One without anything to do.
    program.send({.title = u"Simples"_s});
    QVERIFY(!m_notices->open(notice(u"Simples"_s).id));
    QVERIFY(cards().isEmpty() && notice(u"Simples"_s).read);
}

void NoticesTest::residentOne()
{
    Program program(u"Tocador"_s);
    const uint number =
        program.send({.title = u"Faixa"_s, .actions = {u"next"_s, u"Próxima"_s}, .hints = {{u"resident"_s, true}}});
    const QString id = notice(u"Faixa"_s).id;
    m_notices->choose(id, u"next"_s);
    m_notices->choose(id, u"next"_s);
    QTRY_COMPARE(program.told, QStringList(2, u"action %1 next"_s.arg(number)));
    QCOMPARE(cards(), QStringList{u"Faixa"_s});
}

void NoticesTest::replaces()
{
    Program program(u"Cópia"_s);
    const uint number = program.send({.title = u"10%"_s});
    program.send({.title = u"Outra"_s});
    const QString id = notice(u"10%"_s).id;
    QCOMPARE(program.send({.title = u"50%"_s, .replaced = number}), number);
    // The same one, in its place on the screen and first in the list.
    QCOMPARE(notice(u"50%"_s).id, id);
    QCOMPARE(cards(), QStringList({u"Outra"_s, u"50%"_s}));
    QCOMPARE(titles(), QStringList({u"50%"_s, u"Outra"_s}));
    QCOMPARE(m_appeared->count(), 2); // Without another sound.
    m_notices->setRead(id, true);
    m_notices->dismiss(id);
    // News of it come back to the screen.
    program.send({.title = u"100%"_s, .replaced = number});
    QCOMPARE(cards(), QStringList({u"100%"_s, u"Outra"_s}));
    QVERIFY(!notice(u"100%"_s).read);
    // One that does not exist gets a number of its own.
    QVERIFY(program.send({.title = u"Nova"_s, .replaced = 4000}) != 4000);
}

void NoticesTest::withdraws()
{
    Program program(u"Correio"_s);
    const uint number = program.send({.title = u"Mensagem"_s});
    program.call(u"CloseNotification"_s, {number});
    QTRY_COMPARE(program.told, QStringList{u"closed %1 3"_s.arg(number)});
    QVERIFY(titles().isEmpty() && cards().isEmpty());
    QCOMPARE(program.call(u"CloseNotification"_s, {number}).type(), QDBusMessage::ErrorMessage);
    QCOMPARE(program.call(u"CloseNotification"_s, {0U}).type(), QDBusMessage::ErrorMessage);
}

void NoticesTest::leavesTheScreen()
{
    Program program(u"Correio"_s);
    QElapsedTimer time;
    time.start();
    // Too short to be read, so it stays a little longer.
    program.send({.title = u"Curta"_s, .actions = {u"a"_s, u"A"_s}, .timeout = 1});
    QTRY_VERIFY_WITH_TIMEOUT(cards().isEmpty(), 4000);
    QVERIFY2(time.elapsed() >= 2000 && time.elapsed() < 3500, qPrintable(QString::number(time.elapsed())));
    // It is still in the list, and can still be answered there.
    QCOMPARE(titles(), QStringList{u"Curta"_s});
    QCOMPARE(notice(u"Curta"_s).actions.size(), 1);
    QVERIFY(!notice(u"Curta"_s).read);
    QVERIFY(program.told.isEmpty());
    time.start();
    program.send({.title = u"Comum"_s});
    QTRY_VERIFY_WITH_TIMEOUT(cards().isEmpty(), 9000);
    QVERIFY2(time.elapsed() >= Notices::cardTime && time.elapsed() < Notices::cardTime + 1500,
             qPrintable(QString::number(time.elapsed())));
}

void NoticesTest::staysWhileHeld()
{
    Program program(u"Correio"_s);
    program.send({.title = u"Curta"_s, .timeout = 2000});
    m_notices->setHeld(true);
    QTest::qWait(2600);
    QCOMPARE(cards(), QStringList{u"Curta"_s});
    m_notices->setHeld(false);
    QTest::qWait(1000);
    QCOMPARE(cards(), QStringList{u"Curta"_s});
    QTRY_VERIFY_WITH_TIMEOUT(cards().isEmpty(), 3000);
}

void NoticesTest::urgentOne()
{
    Program program(u"Sistema"_s);
    program.send({.title = u"Urgente"_s, .hints = {{u"urgency"_s, QVariant::fromValue(uchar(2))}}, .timeout = 2000});
    program.send({.title = u"Fica"_s, .timeout = 0});
    program.send({.title = u"Curta"_s, .timeout = 2000});
    QVERIFY(notice(u"Urgente"_s).urgent && !notice(u"Fica"_s).urgent);
    QTRY_COMPARE_WITH_TIMEOUT(cards(), QStringList({u"Fica"_s, u"Urgente"_s}), 4000);
    QTest::qWait(500);
    QCOMPARE(cards().size(), 2);
    m_notices->dismiss(notice(u"Urgente"_s).id);
    QCOMPARE(cards(), QStringList{u"Fica"_s});
}

void NoticesTest::mostOnTheScreen()
{
    Program program(u"Correio"_s);
    const QVariantMap urgent{{u"urgency"_s, QVariant::fromValue(uchar(2))}};
    program.send({.title = u"U1"_s, .hints = urgent});
    for (const auto &title : {u"1"_s, u"2"_s, u"3"_s}) {
        program.send({.title = title});
    }
    QCOMPARE(cards(), QStringList({u"3"_s, u"2"_s, u"U1"_s}));
    program.send({.title = u"U2"_s, .hints = urgent});
    program.send({.title = u"U3"_s, .hints = urgent});
    QCOMPARE(cards(), QStringList({u"U3"_s, u"U2"_s, u"U1"_s}));
    // Something new is always seen.
    program.send({.title = u"4"_s});
    QCOMPARE(cards(), QStringList({u"4"_s, u"U3"_s, u"U2"_s}));
    QCOMPARE(titles().size(), 7);
}

void NoticesTest::passingOne()
{
    Program program(u"Volume"_s);
    const QVariantMap passing{{u"transient"_s, true}};
    const uint number = program.send({.title = u"Passageira"_s, .hints = passing, .timeout = 2000});
    QCOMPARE(cards(), QStringList{u"Passageira"_s});
    QVERIFY(titles().isEmpty() && m_notices->unread() == 0);
    QTRY_COMPARE_WITH_TIMEOUT(program.told, QStringList{u"closed %1 1"_s.arg(number)}, 4000);
    const uint second = program.send({.title = u"Outra"_s, .hints = passing});
    m_notices->dismiss(notice(u"Outra"_s).id);
    QTRY_COMPARE(program.told.last(), u"closed %1 2"_s.arg(second));
    const uint third = program.send({.title = u"Com botão"_s, .actions = {u"a"_s, u"A"_s}, .hints = passing});
    m_notices->choose(notice(u"Com botão"_s).id, u"a"_s);
    QTRY_COMPARE(program.told.mid(2), QStringList({u"action %1 a"_s.arg(third), u"closed %1 2"_s.arg(third)}));
    QVERIFY(cards().isEmpty());
    // Nobody would ever see it.
    m_preferences->setQuiet(true);
    const uint last = program.send({.title = u"Em silêncio"_s, .hints = passing});
    QTRY_COMPARE(program.told.last(), u"closed %1 1"_s.arg(last));
}

// Spec 0023: for something that has a place of its own on the screen.
void NoticesTest::onlyInTheList()
{
    Program program(u"Portais"_s);
    const QVariantMap hints{{u"x-orla-only-list"_s, true}, {u"resident"_s, true}};
    const uint number =
        program.send({.title = u"Tela compartilhada"_s, .actions = {u"stop"_s, u"Encerrar"_s}, .hints = hints});
    QCOMPARE(titles(), QStringList{u"Tela compartilhada"_s});
    QVERIFY(cards().isEmpty() && m_appeared->isEmpty());
    QCOMPARE(m_notices->unread(), 1);
    m_notices->choose(notice(u"Tela compartilhada"_s).id, u"stop"_s);
    QTRY_COMPARE(program.told, QStringList{u"action %1 stop"_s.arg(number)});
    program.send({.title = u"Mudou"_s, .hints = hints, .replaced = number});
    QVERIFY(cards().isEmpty());
    program.call(u"CloseNotification"_s, {number});
    QTRY_VERIFY(titles().isEmpty());
}

void NoticesTest::forTheLockScreen()
{
    open(true);
    Program program(u"Banco"_s);
    program.send({.title = u"Comum"_s});
    program.send({.title = u"Só quem"_s, .hints = {{u"x-orla-lock"_s, u"sender"_s}}});
    program.send({.title = u"Segredo"_s, .hints = {{u"x-orla-lock"_s, u"nothing"_s}}});
    program.send({.title = u"Estranho"_s, .hints = {{u"x-orla-lock"_s, u"<b>"_s}}});
    program.send({.title = u"Número"_s, .hints = {{u"x-orla-lock"_s, 3}}});
    const auto check = [this] {
        QCOMPARE(notice(u"Comum"_s).lock, QString());
        QCOMPARE(notice(u"Só quem"_s).lock, u"sender"_s);
        QCOMPARE(notice(u"Segredo"_s).lock, u"nothing"_s);
        // Only those two mean something.
        QCOMPARE(notice(u"Estranho"_s).lock, QString());
        QCOMPARE(notice(u"Número"_s).lock, QString());
    };
    check();
    // In the next session too.
    open(true);
    QCOMPARE(titles().size(), 5);
    check();
}

void NoticesTest::quiet()
{
    Program program(u"Correio"_s);
    m_preferences->setQuiet(true);
    const uint number = program.send({.title = u"Em silêncio"_s});
    // A program may say that anything is urgent.
    program.send({.title = u"Urgente"_s, .hints = {{u"urgency"_s, QVariant::fromValue(uchar(2))}}});
    QCOMPARE(titles().size(), 2);
    QVERIFY(cards().isEmpty() && m_appeared->isEmpty());
    QCOMPARE(m_notices->unread(), 2);
    m_preferences->setQuiet(false);
    QVERIFY(cards().isEmpty());
    program.send({.title = u"De novo"_s, .replaced = number});
    QCOMPARE(cards(), QStringList{u"De novo"_s});
    // One that is there goes on telling the truth.
    m_preferences->setQuiet(true);
    program.send({.title = u"Mudou"_s, .replaced = number});
    QCOMPARE(cards(), QStringList{u"Mudou"_s});
    QCOMPARE(m_appeared->count(), 1);
}

void NoticesTest::mutedSender()
{
    Program loud(u"Loja"_s);
    Program other(u"Correio"_s);
    loud.send({.title = u"Oferta"_s});
    m_notices->clear();
    m_preferences->setMuted(u"name:Loja"_s, true);
    loud.send({.title = u"Outra oferta"_s});
    other.send({.title = u"Mensagem"_s});
    QCOMPARE(cards(), QStringList{u"Mensagem"_s});
    QCOMPARE(titles().size(), 2);
    QTRY_COMPARE(m_preferences->known(), QStringList({u"name:Loja"_s, u"name:Correio"_s}));
    // It is still so in the next session.
    const KConfig file(u"orla-notices-testrc"_s, KConfig::SimpleConfig);
    QCOMPARE(NoticeChoices::read(file.group(u"Notices"_s)).muted, QStringList{u"name:Loja"_s});
    m_preferences->setMuted(u"name:Loja"_s, false);
    loud.send({.title = u"Mais uma"_s});
    QCOMPARE(cards().first(), u"Mais uma"_s);
}

// One that has another name each time does not write each time, nor take the applications out of the list.
void NoticesTest::manySenders()
{
    m_preferences->meet(u"org.orla.Notes.desktop"_s);
    QSignalSpy changed(m_preferences.get(), &NoticePreferences::changed);
    for (int i = 0; i < 150; ++i) {
        m_preferences->meet(u"name:Cópia %1"_s.arg(i));
        if (i == 60) {
            QTRY_COMPARE(changed.count(), 1);
        }
    }
    QTRY_COMPARE(changed.count(), 2);
    QCOMPARE(m_preferences->known().size(), 100);
    QCOMPARE(m_preferences->known().first(), u"org.orla.Notes.desktop"_s);
    QCOMPARE(m_preferences->known().last(), u"name:Cópia 149"_s);
}

void NoticesTest::whoSent()
{
    Program program(u"nome interno"_s);
    m_notices->setIdentify([](const QString &entry, const QString &name) {
        return entry == "org.example.Mail"_L1
                   ? NoticeSender{.application = u"org.example.Mail.desktop"_s, .name = u"Correio"_s, .icon = u"mail"_s}
                   : NoticeSender{.application = {}, .name = name};
    });
    for (const auto &entry : {u"org.example.Mail"_s, u"org.example.Mail.desktop"_s}) {
        program.send({.title = u"Mensagem"_s, .hints = {{u"desktop-entry"_s, entry}}});
        const Notice shown = m_notices->all()->items().first();
        QCOMPARE(shown.application, u"org.example.Mail.desktop"_s);
        QCOMPARE(shown.sender, shown.application);
        QCOMPARE(shown.name, u"Correio"_s);
        QCOMPARE(shown.icon, u"mail"_s);
    }
    program.send({.title = u"Falsa"_s, .hints = {{u"desktop-entry"_s, u"../../etc/x"_s}}, .icon = u"mail-unread"_s});
    QCOMPARE(notice(u"Falsa"_s).application, QString());
    QCOMPARE(notice(u"Falsa"_s).sender, u"name:nome interno"_s);
    QCOMPARE(notice(u"Falsa"_s).icon, u"mail-unread"_s);

    // One of Orla has the icon of the application that it leads to.
    m_notices->tell(u"letters"_s, u"Correio parado"_s, u"Sem rede."_s, u"org.example.Mail.desktop"_s);
    QCOMPARE(notice(u"Correio parado"_s).icon, u"mail"_s);
    QCOMPARE(notice(u"Correio parado"_s).name, u"Correio"_s);
    QCOMPARE(notice(u"Correio parado"_s).sender, u"org.example.Mail.desktop"_s);
    m_notices->tell(u"letters"_s, u"Outro assunto"_s, u"Sem aplicativo."_s);
    QCOMPARE(notice(u"Outro assunto"_s).icon, QString());
    QCOMPARE(notice(u"Outro assunto"_s).name, u"Orla"_s);
    QCOMPARE(notice(u"Outro assunto"_s).sender, u"orla"_s);
    // One that insists comes in "do not disturb" too, but not from an application that the person silenced.
    m_preferences->setQuiet(true);
    m_notices->tell(u"letters"_s, u"Insiste"_s, {}, u"org.example.Mail.desktop"_s, true);
    QVERIFY(cards().contains(u"Insiste"_s));
    m_preferences->setMuted(u"org.example.Mail.desktop"_s, true);
    m_notices->tell(u"letters"_s, u"Calado"_s, {}, u"org.example.Mail.desktop"_s, true);
    QVERIFY(!cards().contains(u"Calado"_s) && notice(u"Calado"_s).urgent);
    m_preferences->setMuted(u"org.example.Mail.desktop"_s, false);
    m_preferences->setQuiet(false);

    // Another icon, and then no such application: also for the notices that are already there.
    m_notices->setIdentify([](const QString &entry, const QString &name) {
        return NoticeSender{.application = entry + ".desktop"_L1, .name = name, .icon = u"letter"_s, .ownIcon = true};
    });
    QCOMPARE(notice(u"Mensagem"_s).icon, u"letter"_s);
    QVERIFY(notice(u"Mensagem"_s).ownIcon);
    m_notices->setIdentify([](const QString &, const QString &name) { return NoticeSender{.name = name}; });
    QCOMPARE(notice(u"Mensagem"_s).icon, QString());
    QVERIFY(!notice(u"Mensagem"_s).ownIcon);
    QCOMPARE(notice(u"Mensagem"_s).name, u"Correio"_s);
    QCOMPARE(notice(u"Falsa"_s).icon, u"mail-unread"_s);
}

void NoticesTest::programThatEnds()
{
    auto program = std::make_unique<Program>(u"Correio"_s);
    program->send({.title = u"Mensagem"_s, .actions = {u"default"_s, u"Abrir"_s, u"a"_s, u"A"_s}});
    QCOMPARE(notice(u"Mensagem"_s).actions.size(), 1);
    program.reset();
    QTRY_VERIFY(notice(u"Mensagem"_s).actions.isEmpty());
    QCOMPARE(cards(), QStringList{u"Mensagem"_s});
    QVERIFY(!m_notices->open(notice(u"Mensagem"_s).id));
}

void NoticesTest::pictures()
{
    Program program(u"Correio"_s);
    QImage large(400, 200, QImage::Format_RGB888);
    large.fill(QColor(200, 30, 40));
    const QString file = m_folder->filePath(u"foto.png"_s);
    QVERIFY(large.save(file));
    const PictureData data{.width = 400,
                           .height = 200,
                           .row = static_cast<int>(large.bytesPerLine()),
                           .transparent = false,
                           .bits = 8,
                           .colors = 3,
                           .bytes = QByteArray(reinterpret_cast<const char *>(large.constBits()), large.sizeInBytes())};
    const QVariant bytes = QVariant::fromValue(data);
    const Program::Call calls[] = {
        {.title = u"1"_s, .hints = {{u"image-data"_s, bytes}}},
        {.title = u"2"_s, .hints = {{u"image-path"_s, file}}},
        {.title = u"3"_s, .hints = {{u"image-path"_s, QUrl::fromLocalFile(file).toString()}}},
        {.title = u"4"_s, .icon = file},
        {.title = u"5"_s, .hints = {{u"icon_data"_s, bytes}}},
    };
    for (const auto &call : calls) {
        program.send(call);
        const Notice shown = notice(call.title);
        QVERIFY2(shown.picture.startsWith(shown.id + u'/'), qPrintable(call.title));
        const QImage picture = m_notices->picture(shown.id);
        QCOMPARE(picture.size(), QSize(128, 64));
        QCOMPARE(picture.pixelColor(64, 32), QColor(200, 30, 40));
    }
    // One that takes several frames to read comes a moment later, and only for its own notice.
    const QString screen = m_folder->filePath(u"tela.png"_s);
    QVERIFY(large.scaled(8000, 4000).save(screen));
    const uint number = program.send({.title = u"6"_s, .hints = {{u"image-path"_s, screen}}});
    QVERIFY(notice(u"6"_s).picture.isEmpty());
    QTRY_VERIFY(!notice(u"6"_s).picture.isEmpty());
    const Notice shown = notice(u"6"_s);
    QCOMPARE(m_notices->picture(shown.id).size(), QSize(128, 64));
    QCOMPARE(std::ranges::find(m_notices->cards()->items(), shown.id, &Notice::id)->picture, shown.picture);
    // The old one stays until there is another one.
    program.send({.title = u"6"_s, .replaced = number, .icon = screen});
    QCOMPARE(notice(u"6"_s).picture, shown.picture);
    QTRY_VERIFY(notice(u"6"_s).picture != shown.picture);
    program.send({.title = u"6"_s, .replaced = number, .icon = screen});
    program.send({.title = u"6"_s, .replaced = number});
    QTest::qWait(300);
    QVERIFY(notice(u"6"_s).picture.isEmpty() && m_notices->picture(shown.id).isNull());
    // The last row of the standard ends with its last pixel, and not with what completes it.
    PictureData narrow{.width = 33, .height = 33, .row = 100, .bytes = QByteArray(100 * 32 + 99, '\x7f')};
    program.send({.title = u"7"_s, .hints = {{u"image-data"_s, QVariant::fromValue(narrow)}}});
    QCOMPARE(m_notices->picture(notice(u"7"_s).id).size(), QSize(33, 33));
    // It goes away together with its notice.
    const QString id = notice(u"1"_s).id;
    m_notices->remove(id);
    QVERIFY(m_notices->picture(id).isNull());
}

void NoticesTest::strangePictures_data()
{
    QTest::addColumn<QVariantMap>("hints");
    QTest::addColumn<QString>("icon");
    const auto data = [](const PictureData &one) { return QVariantMap{{u"image-data"_s, QVariant::fromValue(one)}}; };
    QTest::newRow("too few bytes") << data({.width = 100, .height = 100, .row = 300, .bytes = QByteArray(300, 'x')})
                                   << QString();
    QTest::newRow("no size") << data({.width = 0, .height = 0, .row = 0}) << QString();
    QTest::newRow("less than nothing") << data({.width = -5, .height = -5, .row = -15, .bytes = QByteArray(300, 'x')})
                                       << QString();
    QTest::newRow("enormous")
        << data({.width = 2000000000, .height = 2000000000, .row = 2000000000, .bytes = QByteArray(300, 'x')})
        << QString();
    QTest::newRow("short row") << data({.width = 10, .height = 10, .row = 3, .bytes = QByteArray(300, 'x')})
                               << QString();
    QTest::newRow("other colors")
        << data({.width = 10, .height = 10, .row = 30, .colors = 7, .bytes = QByteArray(300, 'x')}) << QString();
    QTest::newRow("other type") << QVariantMap{{u"image-data"_s, u"text"_s}} << QString();
    QTest::newRow("missing file") << QVariantMap{{u"image-path"_s, u"/nowhere/x.png"_s}} << QString();
    // Something that never ends, and something that is not a picture.
    QTest::newRow("device") << QVariantMap{{u"image-path"_s, u"/dev/zero"_s}} << u"/dev/zero"_s;
    QTest::newRow("text") << QVariantMap{{u"image-path"_s, u"file:///etc/hostname"_s}} << u"/etc/hostname"_s;
    QTest::newRow("folder") << QVariantMap{{u"image-path"_s, u"/etc"_s}} << u"/"_s;
    QTest::newRow("network") << QVariantMap{{u"image-path"_s, u"https://example.org/x.png"_s}}
                             << u"https://example.org/x.png"_s;
}

void NoticesTest::strangePictures()
{
    QFETCH(QVariantMap, hints);
    QFETCH(QString, icon);
    Program program(u"Estranho"_s);
    QVERIFY(program.send({.title = u"Título"_s, .hints = hints, .icon = icon}) > 0);
    QCOMPARE(titles(), QStringList{u"Título"_s});
    QVERIFY(notice(u"Título"_s).picture.isEmpty());
}

void NoticesTest::readAndRemove()
{
    Program program(u"Correio"_s);
    const uint first = program.send({.title = u"1"_s});
    program.send({.title = u"2"_s});
    program.send({.title = u"3"_s});
    m_notices->setRead(notice(u"1"_s).id, true);
    QCOMPARE(m_notices->unread(), 2);
    m_notices->setRead(notice(u"1"_s).id, false);
    m_notices->readAll();
    QCOMPARE(m_notices->unread(), 0);
    m_notices->remove(notice(u"1"_s).id);
    QCOMPARE(titles(), QStringList({u"3"_s, u"2"_s}));
    QCOMPARE(cards(), titles());
    QTRY_COMPARE(program.told, QStringList{u"closed %1 2"_s.arg(first)});
    m_notices->clear();
    QVERIFY(titles().isEmpty() && cards().isEmpty());
    QTRY_COMPARE(program.told.size(), 3);
    m_notices->clear();
    m_notices->remove(u"nobody"_s);
}

void NoticesTest::history()
{
    const QString file = m_folder->filePath(u"state/notices.json"_s);
    open(true);
    Program program(u"Correio"_s);
    program.send(
        {.title = u"Lida"_s, .body = u"Use &lt;b&gt;\nagora"_s, .actions = {u"default"_s, u"Abrir"_s, u"a"_s, u"A"_s}});
    program.send({.title = u"Passageira"_s, .hints = {{u"transient"_s, true}}});
    program.send({.title = u"Urgente"_s, .hints = {{u"urgency"_s, QVariant::fromValue(uchar(2))}}});
    m_notices->setRead(notice(u"Lida"_s).id, true);
    const Notice before = notice(u"Lida"_s);
    QTRY_VERIFY(QFile::exists(file));
    QCOMPARE(QFile::permissions(file) & (QFile::ReadGroup | QFile::WriteGroup | QFile::ReadOther | QFile::WriteOther),
             QFile::Permissions());
    // Also what came right before the end.
    program.send({.title = u"Última"_s});
    open(true);
    QCOMPARE(titles(), QStringList({u"Última"_s, u"Urgente"_s, u"Lida"_s}));
    QVERIFY(cards().isEmpty() && notice(u"Urgente"_s).urgent);
    const Notice after = notice(u"Lida"_s);
    QCOMPARE(after.id, before.id);
    QCOMPARE(after.at, before.at);
    QCOMPARE(after.body, u"Use <b>\nagora"_s);
    QVERIFY(after.read && after.actions.isEmpty());
    // The numbers of the programs begin again, and do not reach those of before, nor those that a program still knows
    // from a shell that ended.
    const uint number = program.send({.title = u"Nova"_s, .replaced = 1});
    QVERIFY(number > 1000);
    QCOMPARE(program.send({.title = u"Nova"_s, .replaced = number}), number);
    QCOMPARE(titles().size(), 4);
    m_notices->clear();
    QVERIFY(!QFile::exists(file));
    QTest::qWait(1200);
    QVERIFY(!QFile::exists(file));
}

void NoticesTest::damagedHistory_data()
{
    QTest::addColumn<QByteArray>("text");
    QTest::addColumn<int>("count");
    QTest::newRow("empty") << QByteArray() << 0;
    QTest::newRow("cut") << QByteArray(R"({"version":1,"notices":[{"id":"1")") << 0;
    QTest::newRow("another type") << QByteArray(R"({"version":1,"notices":{"id":"1"}})") << 0;
    QTest::newRow("strange ones")
        << QByteArray(
               R"({"notices":[4,null,{},{"id":"1","title":"Sem data"},{"id":"2","title":"Boa","at":"2026-12-23T12:00:00.000Z"},{"id":"2","title":"Repetida","at":"2026-12-23T12:00:00.000Z"}]})")
        << 1;
}

void NoticesTest::damagedHistory()
{
    QFETCH(QByteArray, text);
    QFETCH(int, count);
    QDir(m_folder->path()).mkpath(u"state"_s);
    QFile file(m_folder->filePath(u"state/notices.json"_s));
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(text);
    file.close();
    open(true);
    QCOMPARE(m_notices->count(), count);
    Program program(u"Correio"_s);
    program.send({.title = u"Nova"_s});
    QCOMPARE(m_notices->count(), count + 1);
}

void NoticesTest::many()
{
    open(true);
    Program program(u"Insistente"_s);
    program.send({.title = u"Primeiro"_s});
    const QString body(5000, u'x');
    QElapsedTimer time;
    time.start();
    for (int i = 0; i < 1000; ++i) {
        // Without the bus, whose own time is not what matters here.
        QVERIFY(m_notices->receive(u"Insistente"_s, 0, {}, u"Aviso %1"_s.arg(i), body, {u"a"_s, u"A"_s}, {}, -1,
                                   program.bus().baseService()) > 0);
    }
    QVERIFY(time.elapsed() < 5000);
    qInfo() << "1000 notices in" << time.elapsed() << "ms";
    QCOMPARE(m_notices->count(), mostNotices);
    QCOMPARE(cards().size(), Notices::mostCards);
    QCOMPARE(titles().first(), u"Aviso 999"_s);
    QCOMPARE(m_notices->all()->items().first().body.size(), longestNoticeBody);
    // The program knows that nobody will answer to the others.
    QTRY_COMPARE_WITH_TIMEOUT(program.told.size(), 1001 - mostNotices, 30s);
    QVERIFY(program.told.first().endsWith(" 4"_L1));
    // The rest went to the list in silence. Orla itself still has something to say, and so has everybody a while later.
    QVERIFY(m_appeared->count() >= Notices::mostCardsInASecond && m_appeared->count() < 200);
    m_notices->tell(u"battery"_s, u"Bateria"_s, {});
    QCOMPARE(cards().first(), u"Bateria"_s);
    m_notices->remove(u"orla-battery"_s);
    QTest::qWait(1100);
    program.send({.title = u"Depois"_s});
    QCOMPARE(cards().first(), u"Depois"_s);
}

void NoticesTest::fromOrla()
{
    m_notices->tell(u"battery"_s, u"Bateria fraca"_s, u"Fone, 10%"_s);
    m_notices->tell(u"battery"_s, u"Bateria fraca"_s, u"Fone, 5%"_s);
    QCOMPARE(titles(), QStringList{u"Bateria fraca"_s});
    QCOMPARE(m_notices->all()->items().first().body, u"Fone, 5%"_s);
    QCOMPARE(m_notices->all()->items().first().sender, u"orla"_s);
    QCOMPARE(m_appeared->count(), 2);
    m_notices->clear();
    // Only what Orla itself calls urgent passes.
    m_preferences->setQuiet(true);
    m_notices->tell(u"battery"_s, u"Comum"_s, {});
    QVERIFY(cards().isEmpty());
    m_notices->tell(u"power"_s, u"Desligando"_s, {}, {}, true);
    QCOMPARE(cards(), QStringList{u"Desligando"_s});
    // It is not one of the programs that the person can put in silence.
    QVERIFY(m_preferences->known().isEmpty());
}

void NoticesTest::anotherServer()
{
    m_notices.reset();
    Program other(u"outro servidor"_s);
    QVERIFY(other.bus().registerService(service));
    m_notices = std::make_unique<Notices>(QDBusConnection::sessionBus(), m_preferences.get(), QString());
    QVERIFY(!m_notices->isServing());
    QTest::qWait(100);
    QCOMPARE(QDBusConnection::sessionBus().interface()->serviceOwner(service).value(), other.bus().baseService());
    // What Orla itself says does not need the service.
    m_notices->tell(u"a"_s, u"Do Orla"_s, {});
    QCOMPARE(cards(), QStringList{u"Do Orla"_s});
    other.bus().unregisterService(service);
    QTRY_VERIFY(m_notices->isServing());
}

int main(int argc, char **argv)
{
    const QTemporaryDir directory;
    qputenv("XDG_CONFIG_HOME", QFile::encodeName(directory.path()));
    const QCoreApplication application(argc, argv);
    NoticesTest test;
    return QTest::qExec(&test, argc, argv);
}
#include "tst_notices.moc"
