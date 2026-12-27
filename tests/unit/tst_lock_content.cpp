#include "lock_content.h"

#include <QBuffer>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSignalSpy>
#include <QTest>

using namespace Qt::StringLiterals;
using Orla::LockContent;

namespace
{
QString text(const QJsonObject &object)
{
    return QString::fromUtf8(QJsonDocument(object).toJson(QJsonDocument::Compact));
}

QString picture(int size, const char *format = "PNG")
{
    QImage image(size, size, QImage::Format_ARGB32);
    image.fill(Qt::red);
    QByteArray bytes;
    QBuffer buffer(&bytes);
    buffer.open(QIODevice::WriteOnly);
    image.save(&buffer, format);
    return QString::fromLatin1(bytes.toBase64());
}
} // namespace

// Plays the part of the shell. "Content" is all that it says.
class InventedPlace : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.orla.Lock")

public:
    QString content;
    QStringList asked;

public Q_SLOTS:
    [[nodiscard]] Q_SCRIPTABLE QString Content()
    {
        return content;
    }
    Q_SCRIPTABLE void Act(const QString &action)
    {
        asked.append(action);
    }

Q_SIGNALS:
    Q_SCRIPTABLE void ContentChanged();
};

// Spec 0022: the program that guards the password believes nothing of what the session tells.
class LockContentTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void readsEverything();
    void nothingBadStays_data();
    void nothingBadStays();
    void amountsHaveLimits();
    void textsAreLines();
    void picturesAreSmallAndSafe();
    void namesOfSymbolsAreNotPaths();
    void onlyKnownActions();
    void asksTheShell();

private:
    // Without a bus: it only reads what the test gives it.
    const QDBusConnection m_none{u"none"_s};
};

void LockContentTest::readsEverything()
{
    LockContent content(m_none);
    const QSignalSpy changed(&content, &LockContent::changed);
    content.read(text({
        {u"notices"_s, QJsonArray{QJsonObject{{u"id"_s, u"7"_s},
                                              {u"title"_s, u"Correio"_s},
                                              {u"body"_s, u"Novo aviso"_s},
                                              {u"moment"_s, u"agora"_s},
                                              {u"picture"_s, picture(72)}},
                                  QJsonObject{{u"id"_s, u"8"_s}, {u"title"_s, u"Orla"_s}, {u"own"_s, u"notices"_s}}}},
        {u"unread"_s, 5},
        {u"next"_s, QJsonObject{{u"title"_s, u"Dentista"_s}, {u"when"_s, u"Hoje"_s}}},
        {u"media"_s, QJsonObject{{u"title"_s, u"Maré"_s}, {u"by"_s, u"Duna"_s}, {u"playing"_s, true}}},
        {u"indicators"_s, QJsonArray{QJsonObject{{u"symbol"_s, u"wifi"_s}, {u"name"_s, u"Casa"_s}},
                                     QJsonObject{{u"text"_s, u"82%"_s}, {u"name"_s, u"Bateria"_s}}}},
        {u"actions"_s, QJsonArray{u"turnOff"_s, u"suspend"_s}},
        {u"hasWindows"_s, true},
        {u"trouble"_s, QJsonObject{{u"title"_s, u"Agora não"_s}, {u"text"_s, u"Gravando"_s}, {u"number"_s, 3}}},
    }));
    QCOMPARE(changed.count(), 1);
    QCOMPARE(content.notices().size(), 2);
    const QVariantMap first = content.notices().at(0).toMap();
    QCOMPARE(first[u"title"_s].toString(), u"Correio"_s);
    QCOMPARE(content.picture(first[u"picture"_s].toString()).size(), QSize(72, 72));
    QCOMPARE(content.notices().at(1).toMap()[u"own"_s].toString(), u"notices"_s);
    QCOMPARE(content.unread(), 5);
    QCOMPARE(content.next()[u"when"_s].toString(), u"Hoje"_s);
    QVERIFY(content.media()[u"playing"_s].toBool());
    QCOMPARE(content.indicators().size(), 2);
    QCOMPARE(content.actions(), QStringList({u"suspend"_s, u"turnOff"_s}));
    QVERIFY(content.hasWindows());
    QCOMPARE(content.trouble()[u"number"_s].toInt(), 3);
}

void LockContentTest::nothingBadStays_data()
{
    QTest::addColumn<QString>("answer");
    QTest::newRow("empty") << QString();
    QTest::newRow("not JSON") << u"{\"notices\": ["_s;
    QTest::newRow("a list") << u"[1, 2]"_s;
    QTest::newRow("other types")
        << uR"({"notices": {"id": 1}, "unread": "many", "next": [], "media": 4, "indicators": "wifi", "actions": true,
               "hasWindows": "yes", "trouble": null})"_s;
    QTest::newRow("wrong things in lists")
        << uR"({"notices": [1, null, "x", {}], "indicators": [2, {}], "actions": [{}]})"_s;
    QTest::newRow("less than none") << uR"({"unread": -4})"_s;
    QTest::newRow("deep") << QString(100'000, u'[');
    QTest::newRow("huge") << text({{u"next"_s, QJsonObject{{u"title"_s, QString(LockContent::longestAnswer, u'x')}}}});
}

void LockContentTest::nothingBadStays()
{
    QFETCH(const QString, answer);
    LockContent content(m_none);
    // Also not what was there before.
    content.read(text({{u"unread"_s, 3},
                       {u"actions"_s, QJsonArray{u"suspend"_s}},
                       {u"next"_s, QJsonObject{{u"title"_s, u"Dentista"_s}}}}));
    QCOMPARE(content.unread(), 3);
    content.read(answer);
    QVERIFY(content.notices().isEmpty());
    QCOMPARE(content.unread(), 0);
    QVERIFY(content.next().isEmpty() && content.media().isEmpty() && content.trouble().isEmpty());
    QVERIFY(content.indicators().isEmpty() && content.actions().isEmpty());
    QVERIFY(!content.hasWindows());
}

void LockContentTest::amountsHaveLimits()
{
    QJsonArray notices, indicators;
    for (int i = 0; i < 50; ++i) {
        notices.append(QJsonObject{{u"id"_s, QString::number(i)}, {u"title"_s, u"x"_s}});
        indicators.append(QJsonObject{{u"symbol"_s, u"wifi"_s}});
    }
    LockContent content(m_none);
    content.read(text({{u"notices"_s, notices}, {u"indicators"_s, indicators}}));
    QCOMPARE(content.notices().size(), LockContent::mostNotices);
    QCOMPARE(content.indicators().size(), LockContent::mostIndicators);
}

void LockContentTest::textsAreLines()
{
    LockContent content(m_none);
    // An override of direction could make a text look like another one.
    content.read(text({{u"next"_s, QJsonObject{{u"title"_s, u" Um\n\n\tdois \u202Etrês\u2066 "_s},
                                               {u"when"_s, QString(5'000, u'y')}}}}));
    QCOMPARE(content.next()[u"title"_s].toString(), u"Um dois três"_s);
    QCOMPARE(content.next()[u"when"_s].toString().size(), LockContent::longestText);
}

void LockContentTest::picturesAreSmallAndSafe()
{
    const auto pictureOf = [this](const QString &sent) {
        LockContent content(m_none);
        content.read(text(
            {{u"notices"_s, QJsonArray{QJsonObject{{u"id"_s, u"1"_s}, {u"title"_s, u"x"_s}, {u"picture"_s, sent}}}}}));
        // The notice stays, with the icon of any other.
        return content.notices().size() == 1 && content.notices().at(0).toMap().contains(u"picture"_s);
    };
    QVERIFY(pictureOf(picture(LockContent::biggestPicture)));
    QVERIFY(!pictureOf(picture(LockContent::biggestPicture + 1)));
    QVERIFY(!pictureOf(picture(72, "BMP")));
    QVERIFY(!pictureOf(u"not a picture"_s));
    QVERIFY(!pictureOf(picture(72).first(60)));
    QVERIFY(!pictureOf(QString::fromLatin1(QByteArray(LockContent::longestPicture + 10, 'x').toBase64())));
    QVERIFY(!pictureOf(
        QString::fromLatin1(QByteArray("<svg xmlns='http://www.w3.org/2000/svg' width='9' height='9'/>").toBase64())));
}

void LockContentTest::namesOfSymbolsAreNotPaths()
{
    LockContent content(m_none);
    content.read(text({
        {u"notices"_s,
         QJsonArray{QJsonObject{{u"id"_s, u"1"_s}, {u"title"_s, u"x"_s}, {u"own"_s, u"../../etc/passwd"_s}}}},
        {u"indicators"_s, QJsonArray{QJsonObject{{u"symbol"_s, u"/home/x"_s}, {u"name"_s, u"x"_s}}}},
    }));
    QCOMPARE(content.notices().at(0).toMap()[u"own"_s].toString(), QString());
    QVERIFY(content.indicators().isEmpty());
}

void LockContentTest::onlyKnownActions()
{
    LockContent content(m_none);
    content.read(text({{u"actions"_s, QJsonArray{u"unlock"_s, u"restart"_s, u"restart"_s, u"format"_s, 4}}}));
    QCOMPARE(content.actions(), QStringList{u"restart"_s});
}

void LockContentTest::asksTheShell()
{
    QDBusConnection shell = QDBusConnection::connectToBus(QDBusConnection::SessionBus, u"shell"_s);
    LockContent content(QDBusConnection::sessionBus());
    QSignalSpy changed(&content, &LockContent::changed);
    // Nobody is there: it is empty, and says so once.
    QVERIFY(changed.wait());
    QCOMPARE(content.unread(), 0);

    InventedPlace place;
    place.content = text({{u"unread"_s, 2}});
    const auto parts = QDBusConnection::ExportScriptableSlots | QDBusConnection::ExportScriptableSignals;
    QVERIFY(shell.registerObject(u"/org/orla/Lock"_s, &place, parts));
    QVERIFY(shell.registerService(u"org.orla.Shell"_s));
    QTRY_COMPARE(content.unread(), 2);
    place.content = text({{u"unread"_s, 3}});
    Q_EMIT place.ContentChanged();
    QTRY_COMPARE(content.unread(), 3);
    content.act(u"media:next"_s);
    QTRY_COMPARE(place.asked, QStringList{u"media:next"_s});
    // The shell ends.
    QVERIFY(shell.unregisterService(u"org.orla.Shell"_s));
    QTRY_COMPARE(content.unread(), 0);
    QDBusConnection::disconnectFromBus(u"shell"_s);
}

QTEST_GUILESS_MAIN(LockContentTest)

#include "tst_lock_content.moc"
