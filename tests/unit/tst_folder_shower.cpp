#include "folder_shower.h"

#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusReply>
#include <QTest>

using namespace Orla;
using namespace Qt::StringLiterals;

// Spec 0027: "show in the folder" of the other programs, over a real bus. The windows are in tests/shell.
class FolderShowerTest : public QObject
{
    Q_OBJECT

    struct Got {
        QString what;
        QList<QUrl> places;
        QString token;
    };
    QList<Got> m_got;
    QDBusConnection m_client = QDBusConnection::connectToBus(QDBusConnection::SessionBus, u"client"_s);

    [[nodiscard]] FolderShower::Ways ways()
    {
        return {.showFolders = [this](const auto &places,
                                      const QString &token) { m_got.append({u"folders"_s, places, token}); },
                .showFiles =
                    [this](const auto &places, bool withProperties, const QString &token) {
                        m_got.append({withProperties ? u"properties"_s : u"files"_s, places, token});
                    }};
    }
    // Answers whether the call was accepted, once it was.
    bool ask(const QString &method, const QVariantList &arguments)
    {
        QDBusMessage message =
            QDBusMessage::createMethodCall(u"org.freedesktop.FileManager1"_s, u"/org/freedesktop/FileManager1"_s,
                                           u"org.freedesktop.FileManager1"_s, method);
        message.setArguments(arguments);
        const QDBusPendingCallWatcher watcher(m_client.asyncCall(message));
        return QTest::qWaitFor([&] { return watcher.isFinished(); }, 3000) && !watcher.isError();
    }

private Q_SLOTS:
    void init()
    {
        m_got.clear();
    }

    void passesOn()
    {
        const FolderShower shower(ways());
        QVERIFY(ask(u"ShowItems"_s,
                    {QStringList{u"file:///tmp/a%20%C3%A7.txt"_s, u"file://localhost/tmp/b/../c"_s}, u"token-1"_s}));
        QVERIFY(ask(u"ShowFolders"_s, {QStringList{u"file:///tmp/"_s}, QString()}));
        QVERIFY(ask(u"ShowItemProperties"_s, {QStringList{u"trash:/one"_s}, u"token 2\nPATH=x"_s}));
        QCOMPARE(m_got.size(), 3);
        QCOMPARE(m_got[0].what, u"files"_s);
        QCOMPARE(m_got[0].places, (QList{QUrl::fromLocalFile(u"/tmp/a ç.txt"_s), QUrl::fromLocalFile(u"/tmp/c"_s)}));
        QCOMPARE(m_got[0].token, u"token-1"_s);
        QCOMPARE(m_got[1].what, u"folders"_s);
        QCOMPARE(m_got[2].what, u"properties"_s);
        QCOMPARE(m_got[2].token, QString());
    }
    // R7 and R8: what is not a file of this computer goes nowhere, and nobody opens a thousand windows.
    void nonsense()
    {
        const FolderShower shower(ways());
        const QStringList strange{QString(),
                                  u"https://example.org/a"_s,
                                  u"/tmp/without-a-kind"_s,
                                  u"file://another.computer/tmp/a"_s,
                                  u"smb://server/tmp"_s,
                                  u"file:relative"_s,
                                  u"--help"_s,
                                  u"file:///tmp/%zz"_s,
                                  u"file:///"_s + QString(20'000, u'x')};
        QVERIFY(ask(u"ShowItems"_s, {strange, QString()}));
        QVERIFY(ask(u"ShowFolders"_s, {QStringList(), QString()}));
        QVERIFY(m_got.isEmpty());
        QVERIFY(!ask(u"ShowItems"_s, {u"file:///tmp"_s, 7}));
        QVERIFY(ask(u"ShowItems"_s, {QStringList(5000, u"file:///tmp/a"_s), QString()}));
        QCOMPARE(m_got.constLast().places.size(), FolderShower::most);
    }
    // Only while the shell is there: then the others can have the name again.
    void givesTheNameBack()
    {
        const auto isTaken = [this] {
            return m_client.interface()->isServiceRegistered(u"org.freedesktop.FileManager1"_s).value();
        };
        {
            const FolderShower shower(ways());
            QVERIFY(isTaken());
            QTest::ignoreMessage(QtWarningMsg,
                                 QRegularExpression(u"Other programs will show folders in another application"_s));
            const FolderShower second(ways());
        }
        QVERIFY(!isTaken());
    }
};

QTEST_GUILESS_MAIN(FolderShowerTest)

#include "tst_folder_shower.moc"
