#include "nested_session_guard.h"

#include <QProcessEnvironment>
#include <QTest>

using namespace Qt::StringLiterals;

class NestedSessionGuardTest : public QObject
{
    Q_OBJECT

private slots:
    void displayDecision_data()
    {
        QTest::addColumn<QString>("display");
        QTest::addColumn<bool>("allowed");

        QTest::newRow("nested socket") << u"orla-dev-1000-42-7"_s << true;
        QTest::newRow("nested socket path") << u"/run/user/1000/orla-dev-1000-42-7"_s << true;
        QTest::newRow("host session") << u"wayland-0"_s << false;
        QTest::newRow("host path") << u"/run/user/1000/wayland-0"_s << false;
        QTest::newRow("prefix only in directory") << u"/tmp/orla-dev-x/wayland-0"_s << false;
        QTest::newRow("prefix not at start") << u"my-orla-dev-1"_s << false;
        QTest::newRow("empty") << QString() << false;
    }

    void displayDecision()
    {
        QFETCH(QString, display);
        QFETCH(bool, allowed);

        QProcessEnvironment environment;
        environment.insert(u"WAYLAND_DISPLAY"_s, display);
        QCOMPARE(!orla::proof::displayRefusal(environment).has_value(), allowed);
    }

    void refusesMissingDisplay()
    {
        QVERIFY(orla::proof::displayRefusal(QProcessEnvironment()).has_value());
    }

    void refusesInheritedConnection()
    {
        QProcessEnvironment environment;
        environment.insert(u"WAYLAND_DISPLAY"_s, u"orla-dev-1000-42-7"_s);
        environment.insert(u"WAYLAND_SOCKET"_s, u"5"_s);
        QVERIFY(orla::proof::displayRefusal(environment).has_value());
    }

    void onlyWaylandPlatformIsAccepted()
    {
        QVERIFY(!orla::proof::platformRefusal(u"wayland").has_value());
        QVERIFY(orla::proof::platformRefusal(u"xcb").has_value());
        QVERIFY(orla::proof::platformRefusal(u"").has_value());
    }
};

QTEST_APPLESS_MAIN(NestedSessionGuardTest)

#include "tst_nested_session_guard.moc"
