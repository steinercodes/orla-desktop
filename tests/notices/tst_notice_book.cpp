#include "notice_book.h"
#include "notice_commands.h"
#include "notice_json.h"
#include "notice_pictures.h"
#include "notice_text.h"
#include "notices.h"

#include <QBuffer>
#include <QJsonDocument>
#include <QJsonObject>
#include <QtTest>

#include <memory>

using namespace Orla;
using namespace Qt::StringLiterals;

// What takes the name of the shell and answers anything.
class StrangeShell : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.orla.Shell.Notices")

public:
    QString state{};
    QByteArray picture{};
    int lists = 0;

public Q_SLOTS:
    Q_SCRIPTABLE QString List()
    {
        ++lists;
        return state;
    }
    Q_SCRIPTABLE [[nodiscard]] QByteArray Picture(const QString &id) const
    {
        Q_UNUSED(id)
        return picture;
    }

Q_SIGNALS:
    Q_SCRIPTABLE void Changed();
};

class NoticeBookTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void init();
    void cleanup();

    void asText();
    void damagedText_data();
    void damagedText();
    void theSameList();
    void whatAPersonDoes();
    void opens();
    void groups();
    void shellComesAndGoes();
    void anotherServer();
    void aBurst();
    void strangeShell();
    void pictures();
    void strangePictures_data();
    void strangePictures();

private:
    void startShell();
    void stopShell();
    void send(const QString &name, const QString &title, const QStringList &actions = {},
              const QVariantMap &hints = {});
    [[nodiscard]] QStringList titles() const;
    [[nodiscard]] static QImage requested(const QString &picture, int side);

    std::unique_ptr<NoticePreferences> m_preferences;
    std::unique_ptr<Notices> m_notices;
    std::unique_ptr<NoticeCommands> m_commands;
    std::unique_ptr<NoticeBook> m_book;
    int m_count = 0;
};

namespace
{
QDBusConnection shellBus()
{
    return QDBusConnection::connectToBus(QDBusConnection::SessionBus, u"test-shell"_s);
}
QDBusConnection appBus()
{
    return QDBusConnection::connectToBus(QDBusConnection::SessionBus, u"test-app"_s);
}

Notice example()
{
    return {.id = u"1-2"_s,
            .sender = u"org.example.Mail.desktop"_s,
            .application = u"org.example.Mail.desktop"_s,
            .name = u"Correio"_s,
            .icon = u"mail"_s,
            .ownIcon = true,
            .picture = u"1-2/77"_s,
            .title = u"Olá & <b>até logo</b>"_s,
            .body = u"Duas\nlinhas"_s,
            .at = QDateTime(QDate(2026, 12, 23), QTime(9, 41, 7, 250)),
            .read = true,
            .urgent = true,
            .lock = u"sender"_s,
            .actions = {{.id = u"a"_s, .name = u"Responder"_s}}};
}

QByteArray png(int width, int height)
{
    QImage image(width, height, QImage::Format_RGB32);
    image.fill(Qt::red);
    QByteArray bytes;
    QBuffer buffer(&bytes);
    buffer.open(QIODevice::WriteOnly);
    image.save(&buffer, "png");
    return bytes;
}
} // namespace

void NoticeBookTest::init()
{
    const auto config = KSharedConfig::openConfig(u"orla-notice-book-testrc"_s, KConfig::SimpleConfig);
    config->deleteGroup(u"Notices"_s);
    m_preferences = std::make_unique<NoticePreferences>(config);
    m_count = 0;
}

void NoticeBookTest::cleanup()
{
    m_book.reset();
    stopShell();
    m_preferences.reset();
    QDBusConnection::disconnectFromBus(u"test-app"_s);
}

void NoticeBookTest::startShell()
{
    m_notices = std::make_unique<Notices>(shellBus(), m_preferences.get(), QString());
    m_commands = std::make_unique<NoticeCommands>(shellBus(), m_notices.get());
}

void NoticeBookTest::stopShell()
{
    m_commands.reset();
    m_notices.reset();
    QDBusConnection::disconnectFromBus(u"test-shell"_s);
}

void NoticeBookTest::send(const QString &name, const QString &title, const QStringList &actions,
                          const QVariantMap &hints)
{
    (void)m_notices->receive(name, 0, {}, title, {}, actions, hints, -1, u":1.999"_s);
    ++m_count;
}

QStringList NoticeBookTest::titles() const
{
    QStringList titles;
    for (const Notice &notice : m_book->all()->items()) {
        titles.append(notice.title);
    }
    return titles;
}

QImage NoticeBookTest::requested(const QString &picture, int side)
{
    NoticePictures provider(appBus());
    std::unique_ptr<QQuickImageResponse> response(provider.requestImageResponse(picture, QSize(side, side)));
    QSignalSpy finished(response.get(), &QQuickImageResponse::finished);
    if (!finished.wait()) {
        return {};
    }
    const std::unique_ptr<QQuickTextureFactory> texture(response->textureFactory());
    return texture ? texture->image() : QImage();
}

void NoticeBookTest::asText()
{
    const Notice notice = example();
    QCOMPARE(noticesFromJson(noticesToJson({notice}, NoticeParts::All), NoticeParts::All), QList<Notice>{notice});
    // Pictures and buttons end with the session, also when a file has them.
    Notice kept = notice;
    kept.picture.clear();
    kept.actions.clear();
    QCOMPARE(noticesFromJson(noticesToJson({notice}, NoticeParts::Kept), NoticeParts::All), QList<Notice>{kept});
    QCOMPARE(noticesFromJson(noticesToJson({notice}, NoticeParts::All), NoticeParts::Kept), QList<Notice>{kept});
}

void NoticeBookTest::damagedText_data()
{
    QTest::addColumn<QString>("name");
    QTest::addColumn<QJsonValue>("value");
    QTest::addColumn<int>("count");
    QTest::newRow("whole") << u"read"_s << QJsonValue(false) << 1;
    QTest::newRow("without id") << u"id"_s << QJsonValue(QString()) << 0;
    QTest::newRow("id of another type") << u"id"_s << QJsonValue(12) << 0;
    QTest::newRow("without title") << u"title"_s << QJsonValue() << 0;
    QTest::newRow("without time") << u"at"_s << QJsonValue(u"yesterday"_s) << 0;
    QTest::newRow("strange buttons") << u"actions"_s << QJsonValue(u"a"_s) << 1;
    QTest::newRow("long title") << u"title"_s << QJsonValue(QString(100'000, u'x')) << 1;
    QTest::newRow("long body") << u"body"_s << QJsonValue(QString(100'000, u'x')) << 1;
}

void NoticeBookTest::damagedText()
{
    QFETCH(const QString, name);
    QFETCH(const QJsonValue, value);
    QFETCH(const int, count);
    QJsonObject object = noticesToJson({example()}, NoticeParts::All)[0].toObject();
    object[name] = value;
    const QList<Notice> notices = noticesFromJson({object, object, QJsonValue(3)}, NoticeParts::All);
    QCOMPARE(notices.size(), count);
    for (const Notice &notice : notices) {
        QVERIFY(notice.title.size() <= longestNoticeTitle);
        QVERIFY(notice.body.size() <= longestNoticeBody);
    }
}

void NoticeBookTest::theSameList()
{
    startShell();
    send(u"Correio"_s, u"Um"_s, {u"reply"_s, u"Responder"_s});
    m_book = std::make_unique<NoticeBook>(appBus());
    QVERIFY(m_book->isWaiting());
    QTRY_VERIFY(m_book->isAvailable());
    QVERIFY(!m_book->isWaiting());
    QVERIFY(m_book->isServing());
    QCOMPARE(m_book->all()->items(), m_notices->all()->items());
    QCOMPARE(m_book->all()->items()[0].actions.size(), 1);
    send(u"Barco"_s, u"Dois"_s);
    QTRY_COMPARE(titles(), QStringList({u"Dois"_s, u"Um"_s}));
    QCOMPARE(m_book->unread(), 2);
    m_notices->setRead(m_notices->all()->items()[0].id, true);
    QTRY_COMPARE(m_book->unread(), 1);
    m_notices->remove(m_notices->all()->items()[1].id);
    QTRY_COMPARE(titles(), QStringList(u"Dois"_s));
}

void NoticeBookTest::whatAPersonDoes()
{
    startShell();
    for (const QString &title : {u"Um"_s, u"Dois"_s, u"Três"_s}) {
        send(u"Correio"_s, title);
    }
    m_book = std::make_unique<NoticeBook>(appBus());
    QTRY_COMPARE(m_book->count(), 3);
    m_book->setRead(m_book->all()->items()[1].id, true);
    QTRY_COMPARE(m_book->unread(), 2);
    QVERIFY(m_notices->all()->items()[1].read);
    m_book->remove(m_book->all()->items()[1].id);
    QTRY_COMPARE(titles(), QStringList({u"Três"_s, u"Um"_s}));
    m_book->readAll();
    QTRY_COMPARE(m_book->unread(), 0);
    m_book->clear();
    QTRY_COMPARE(m_book->count(), 0);
    QCOMPARE(m_notices->count(), 0);
}

void NoticeBookTest::opens()
{
    startShell();
    QSignalSpy opened(m_commands.get(), &NoticeCommands::openRequested);
    QSignalSpy chosen(m_commands.get(), &NoticeCommands::choiceRequested);
    send(u"Correio"_s, u"Um"_s, {u"reply"_s, u"Responder"_s});
    m_book = std::make_unique<NoticeBook>(appBus());
    QTRY_COMPARE(m_book->count(), 1);
    const Notice notice = m_book->all()->items()[0];
    m_book->open(notice, nullptr);
    QVERIFY(opened.wait());
    QCOMPARE(opened[0][0].toString(), notice.id);
    m_book->choose(notice, u"reply"_s, nullptr);
    QVERIFY(chosen.wait());
    QCOMPARE(chosen[0][0].toString(), notice.id);
    QCOMPARE(chosen[0][1].toString(), u"reply"_s);
    // One that has just left.
    QSignalSpy refused(m_book.get(), &NoticeBook::refused);
    m_notices->clear();
    m_book->open(notice, nullptr);
    m_book->choose(notice, u"reply"_s, nullptr);
    QTRY_COMPARE(m_book->count(), 0);
    QTest::qWait(50);
    QCOMPARE(opened.count(), 1);
    QCOMPARE(chosen.count(), 1);
    QCOMPARE(refused.count(), 0);
}

void NoticeBookTest::groups()
{
    startShell();
    m_book = std::make_unique<NoticeBook>(appBus());
    send(u"Correio"_s, u"Um"_s);
    send(u"Barco"_s, u"Dois"_s);
    send(u"Correio"_s, u"Três"_s);
    QTRY_COMPARE(m_book->count(), 3);
    QStringList names;
    for (const NoticeGroup &group : m_book->groups()->items()) {
        names.append(group.name);
    }
    QCOMPARE(names, QStringList({u"Correio"_s, u"Barco"_s}));
    m_book->setChosen(u"name:Correio"_s);
    QCOMPARE(titles(), QStringList({u"Três"_s, u"Um"_s}));
    QCOMPARE(m_book->count(), 3);
    QCOMPARE(m_book->unread(), 3);
    // One that is not there is as none.
    m_book->setChosen(u"name:Ninguém"_s);
    QCOMPARE(m_book->chosen(), QString());
    m_book->setChosen(u"name:Barco"_s);
    m_notices->remove(m_book->all()->items()[0].id);
    QTRY_COMPARE(titles(), QStringList({u"Três"_s, u"Um"_s}));
    QCOMPARE(m_book->chosen(), QString());
    QCOMPARE(m_book->groupCount(), 1);
}

void NoticeBookTest::shellComesAndGoes()
{
    m_book = std::make_unique<NoticeBook>(appBus());
    QTRY_VERIFY(!m_book->isWaiting());
    QVERIFY(!m_book->isAvailable());
    QSignalSpy refused(m_book.get(), &NoticeBook::refused);
    m_book->clear();
    QVERIFY(refused.wait());
    startShell();
    send(u"Correio"_s, u"Um"_s);
    QTRY_COMPARE(titles(), QStringList(u"Um"_s));
    stopShell();
    QTRY_VERIFY(!m_book->isAvailable());
    QCOMPARE(m_book->count(), 0);
    startShell();
    QTRY_VERIFY(m_book->isAvailable());
    QCOMPARE(m_book->count(), 0);
}

void NoticeBookTest::anotherServer()
{
    QDBusConnection other = QDBusConnection::connectToBus(QDBusConnection::SessionBus, u"test-other"_s);
    QVERIFY(other.registerService(u"org.freedesktop.Notifications"_s));
    startShell();
    m_book = std::make_unique<NoticeBook>(appBus());
    QTRY_VERIFY(m_book->isAvailable());
    QVERIFY(!m_book->isServing());
    other.unregisterService(u"org.freedesktop.Notifications"_s);
    QTRY_VERIFY(m_book->isServing());
    QDBusConnection::disconnectFromBus(u"test-other"_s);
}

// The book asks only once for many that come together, and has the last ones.
void NoticeBookTest::aBurst()
{
    StrangeShell shell;
    QDBusConnection bus = shellBus();
    QVERIFY(bus.registerObject(QString::fromLatin1(NoticeBook::path), &shell,
                               QDBusConnection::ExportScriptableSlots | QDBusConnection::ExportScriptableSignals));
    QVERIFY(bus.registerService(QString::fromLatin1(NoticeBook::service)));
    m_book = std::make_unique<NoticeBook>(appBus());
    QTRY_VERIFY(m_book->isAvailable());
    const int before = shell.lists;
    for (int i = 0; i < 500; ++i) {
        Q_EMIT shell.Changed();
    }
    QTRY_VERIFY(shell.lists > before);
    QTest::qWait(200);
    QVERIFY2(shell.lists - before < 100, qPrintable(QString::number(shell.lists - before)));
    bus.unregisterObject(QString::fromLatin1(NoticeBook::path));

    startShell();
    QSignalSpy told(m_commands.get(), &NoticeCommands::Changed);
    for (int i = 0; i < 500; ++i) {
        send(u"Correio"_s, QString::number(i));
    }
    QTRY_COMPARE(titles().value(0), u"499"_s);
    QCOMPARE(m_book->count(), mostNotices);
    QCOMPARE(told.count(), 1);
}

void NoticeBookTest::strangeShell()
{
    StrangeShell shell;
    QDBusConnection bus = shellBus();
    QVERIFY(bus.registerObject(QString::fromLatin1(NoticeBook::path), &shell,
                               QDBusConnection::ExportScriptableSlots | QDBusConnection::ExportScriptableSignals));
    QVERIFY(bus.registerService(QString::fromLatin1(NoticeBook::service)));
    QJsonArray many;
    for (int i = 0; i < 1000; ++i) {
        Notice notice = example();
        notice.id = QString::number(i);
        many.append(noticesToJson({notice}, NoticeParts::All)[0]);
    }
    const QString huge = QString::fromUtf8(QJsonDocument(QJsonObject{{u"notices"_s, many}}).toJson());
    const QList<std::pair<QString, int>> states{{{}, 0},
                                                {u"not JSON"_s, 0},
                                                {u"[1, 2]"_s, 0},
                                                {u"{\"notices\": {\"id\": 3}}"_s, 0},
                                                {u"{\"notices\": [1, null, {}, \"a\"]}"_s, 0},
                                                {huge, mostNotices},
                                                {QString(qsizetype(3) * 1024 * 1024, u' ') + huge, 0}};
    m_book = std::make_unique<NoticeBook>(appBus());
    for (const auto &[state, count] : states) {
        shell.state = state;
        const int before = shell.lists;
        Q_EMIT shell.Changed();
        QTRY_VERIFY(shell.lists > before);
        QTRY_COMPARE(m_book->count(), count);
        QTRY_VERIFY(m_book->isAvailable());
    }
    bus.unregisterObject(QString::fromLatin1(NoticeBook::path));
}

void NoticeBookTest::pictures()
{
    startShell();
    QTemporaryDir folder;
    const QString path = folder.filePath(u"photo.png"_s);
    QImage photo(300, 200, QImage::Format_RGB32);
    photo.fill(Qt::blue);
    QVERIFY(photo.save(path));
    (void)m_notices->receive(u"Correio"_s, 0, path, u"Foto"_s, {}, {}, {}, -1, u":1.999"_s);
    const Notice notice = m_notices->all()->items()[0];
    QVERIFY(!notice.picture.isEmpty());
    const QImage picture = requested(notice.picture, 34);
    QCOMPARE(picture.size(), QSize(34, 34));
    QCOMPARE(picture.pixelColor(17, 17), QColor(Qt::blue));
    // Its corners are round.
    QCOMPARE(picture.pixelColor(0, 0).alpha(), 0);
    QVERIFY(requested(u"nobody/1"_s, 34).isNull());
}

void NoticeBookTest::strangePictures_data()
{
    QTest::addColumn<QByteArray>("bytes");
    QTest::addColumn<bool>("shown");
    QTest::newRow("good") << png(64, 64) << true;
    QTest::newRow("nothing") << QByteArray() << false;
    QTest::newRow("not a picture") << QByteArray(4000, 'x') << false;
    QTest::newRow("cut") << png(64, 64).first(60) << false;
    QTest::newRow("too large") << png(4000, 10) << false;
    QTest::newRow("too many bytes") << png(64, 64) + QByteArray(qsizetype(2) * 1024 * 1024, 'x') << false;
}

void NoticeBookTest::strangePictures()
{
    QFETCH(const QByteArray, bytes);
    QFETCH(const bool, shown);
    StrangeShell shell;
    shell.picture = bytes;
    QDBusConnection bus = shellBus();
    QVERIFY(bus.registerObject(QString::fromLatin1(NoticeBook::path), &shell, QDBusConnection::ExportScriptableSlots));
    QVERIFY(bus.registerService(QString::fromLatin1(NoticeBook::service)));
    QCOMPARE(!requested(u"1/2"_s, 34).isNull(), shown);
    bus.unregisterObject(QString::fromLatin1(NoticeBook::path));
}

QTEST_MAIN(NoticeBookTest)

#include "tst_notice_book.moc"
