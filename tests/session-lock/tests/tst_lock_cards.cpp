#include "lock_cards.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QTest>

using namespace orla::proof;
using namespace Qt::StringLiterals;

namespace {

const QStringList secrets{u"Resultado do exame"_s, u"positivo para"_s, u"Consulta com"_s, u"às 15:30"_s, u"Canção"_s, u"Artista"_s};

SessionContent content(int notices = 1)
{
    SessionContent result{{}, u"Consulta com cardiologista"_s, u"Amanhã, às 15:30"_s, u"Canção secreta"_s, u"Artista"_s};
    for (int number = 0; number < notices; ++number) {
        result.notices.append({u"Correio"_s, u"Resultado do exame"_s, u"Deu positivo para gripe"_s,
                               u"/usr/share/icons/mail.svg"_s, u"agora"_s});
    }
    return result;
}

QString sent(const QJsonArray &cards)
{
    return QString::fromUtf8(QJsonDocument(cards).toJson());
}

} // namespace

class LockCardsTest : public QObject
{
    Q_OBJECT

private slots:
    void defaultShowsOnlyTheApplication()
    {
        const QJsonArray cards = lockCards(content(), LockPrivacy());
        QCOMPARE(cards.size(), 1);
        QCOMPARE(cards[0].toObject()["title"_L1].toString(), u"Correio"_s);
        QCOMPARE(cards[0].toObject()["body"_L1].toString(), u"Novo aviso"_s);
        for (const QString &secret : secrets) {
            QVERIFY2(!sent(cards).contains(secret), qPrintable(secret));
        }
    }

    void nothingMeansNothing()
    {
        QCOMPARE(lockCards(content(3), {NoticeContent::Nothing, false, false}).size(), 0);
    }

    void eachChoiceOnlyAddsItsOwnContent_data()
    {
        QTest::addColumn<QString>("setting");
        QTest::addColumn<bool>("agenda");
        QTest::addColumn<bool>("media");
        QTest::addColumn<QStringList>("visible");
        QTest::newRow("full notices") << u"all"_s << false << false << secrets.mid(0, 2);
        QTest::newRow("agenda") << u"app"_s << true << false << secrets.mid(2, 2);
        QTest::newRow("media") << u"app"_s << false << true << secrets.mid(4, 2);
        QTest::newRow("everything") << u"all"_s << true << true << secrets;
    }

    void eachChoiceOnlyAddsItsOwnContent()
    {
        QFETCH(QString, setting);
        QFETCH(bool, agenda);
        QFETCH(bool, media);
        QFETCH(QStringList, visible);
        const QString text = sent(lockCards(content(), {noticeContent(setting), agenda, media}));
        for (const QString &secret : secrets) {
            QCOMPARE(text.contains(secret), visible.contains(secret));
        }
    }

    void unknownSettingIsNotMoreOpenThanTheDefault()
    {
        for (const QString &setting : {u""_s, u"ALL"_s, u"full"_s, u"true"_s, u"app"_s}) {
            QCOMPARE(noticeContent(setting), NoticeContent::ApplicationOnly);
        }
        QCOMPARE(noticeContent(u"none"_s), NoticeContent::Nothing);
    }

    void cardsNeverPassTheRoom()
    {
        for (const qsizetype room : {0, 1, 2, 4}) {
            const auto cards = lockCards(content(9), {NoticeContent::ApplicationOnly, false, false}, room);
            QCOMPARE(cards.size(), room);
            QVERIFY(lockCards(content(9), {NoticeContent::ApplicationOnly, true, true}, room).size() <= room);
        }
        QCOMPARE(lockCards(content(9), {NoticeContent::ApplicationOnly, true, true}, 4).size(), 4);
    }

    void absentSourcesAddNothing()
    {
        QCOMPARE(lockCards({}, {NoticeContent::Everything, true, true}).size(), 0);
    }
};

QTEST_GUILESS_MAIN(LockCardsTest)

#include "tst_lock_cards.moc"
