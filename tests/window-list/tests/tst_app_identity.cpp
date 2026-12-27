#include "app_identity.h"

#include <QTest>

using namespace Qt::StringLiterals;
using orla::proof::AppIdentity;

class AppIdentityTest : public QObject
{
    Q_OBJECT

private slots:
    void resolve_data()
    {
        QTest::addColumn<QString>("appId");
        QTest::addColumn<QString>("expected");

        QTest::newRow("exact id") << u"firefox"_s << u"firefox.desktop"_s;
        QTest::newRow("id with suffix") << u"firefox.desktop"_s << u"firefox.desktop"_s;
        QTest::newRow("reverse domain id") << u"org.gnome.TextEditor"_s << u"org.gnome.TextEditor.desktop"_s;
        QTest::newRow("different case") << u"alacritty"_s << u"Alacritty.desktop"_s;
        QTest::newRow("startup class") << u"Code"_s << u"visual-studio.desktop"_s;
        QTest::newRow("exact id wins over startup class") << u"kept"_s << u"kept.desktop"_s;
        QTest::newRow("ambiguous startup class") << u"Shared"_s << QString();
        QTest::newRow("name is not an identifier") << u"Navegador Firefox"_s << QString();
        QTest::newRow("partial id") << u"fire"_s << QString();
        QTest::newRow("unknown") << u"orla-nested-client"_s << QString();
        QTest::newRow("empty") << QString() << QString();
    }

    void resolve()
    {
        QFETCH(QString, appId);
        QFETCH(QString, expected);
        const AppIdentity identity({
            {u"firefox.desktop"_s, u"Navegador Firefox"_s, u"firefox"_s},
            {u"org.gnome.TextEditor.desktop"_s, u"Editor"_s, {}},
            {u"Alacritty.desktop"_s, u"Alacritty"_s, u"Alacritty"_s},
            {u"visual-studio.desktop"_s, u"Code"_s, u"code"_s},
            {u"kept.desktop"_s, u"Kept"_s, {}},
            {u"other.desktop"_s, u"Other"_s, u"kept"_s},
            {u"one.desktop"_s, u"One"_s, u"shared"_s},
            {u"two.desktop"_s, u"Two"_s, u"shared"_s},
        });
        const auto entry = identity.resolve(appId);
        QCOMPARE(entry ? entry->id : QString(), expected);
    }
};

QTEST_APPLESS_MAIN(AppIdentityTest)

#include "tst_app_identity.moc"
