#include "settings_portal.h"

#include <QColor>
#include <QSignalSpy>
#include <QTest>

using namespace Orla;
using namespace Qt::StringLiterals;

class PortalSettingsTest : public QObject
{
    Q_OBJECT

    static void set(SharedAppearance &appearance, const char *name, const QVariant &value)
    {
        QVERIFY(appearance.setProperty(name, value));
    }

private Q_SLOTS:
    void valuesOfTheStandard()
    {
        SharedAppearance appearance;
        set(appearance, "accent", QColor(255, 0, 51));
        QCOMPARE(appearance.values().value(u"color-scheme"_s), 2U);
        QCOMPARE(appearance.values().value(u"contrast"_s), 0U);
        QCOMPARE(appearance.values().value(u"reduced-motion"_s), 0U);
        const auto accent = appearance.values().value(u"accent-color"_s).value<AccentColor>();
        QCOMPARE(QColor::fromRgbF(float(accent.red), float(accent.green), float(accent.blue)), QColor(255, 0, 51));
        set(appearance, "dark", true);
        set(appearance, "highContrast", true);
        set(appearance, "reducedMotion", true);
        for (const auto &key : {u"color-scheme"_s, u"contrast"_s, u"reduced-motion"_s}) {
            QCOMPARE(appearance.values().value(key), 1U);
        }
    }

    void patternsOfNamespaces_data()
    {
        QTest::addColumn<QStringList>("patterns");
        QTest::addColumn<bool>("asks");
        QTest::newRow("nothing") << QStringList() << true;
        QTest::newRow("empty") << QStringList{{}} << true;
        QTest::newRow("same") << QStringList{u"org.freedesktop.appearance"_s} << true;
        QTest::newRow("star") << QStringList{u"org.freedesktop.*"_s} << true;
        QTest::newRow("one of them") << QStringList{u"org.gnome.*"_s, u"org.freedesktop.appearance"_s} << true;
        QTest::newRow("other") << QStringList{u"org.gnome.*"_s} << false;
        QTest::newRow("beginning") << QStringList{u"org.freedesktop"_s} << false;
    }
    void patternsOfNamespaces()
    {
        QFETCH(const QStringList, patterns);
        QTEST(asksFor(patterns, u"org.freedesktop.appearance"_s), "asks");
        SharedAppearance appearance;
        QObject parent;
        const SettingsPortal portal(appearance, &parent);
        QTEST(!portal.ReadAll(patterns).isEmpty(), "asks");
    }

    // A theme changes the accent too, one after the other.
    void tellsEachChangeOnce()
    {
        SharedAppearance appearance;
        QObject parent;
        const SettingsPortal portal(appearance, &parent);
        const QSignalSpy told(&portal, &SettingsPortal::SettingChanged);
        set(appearance, "dark", true);
        set(appearance, "accent", QColor(Qt::green));
        set(appearance, "highContrast", true);
        set(appearance, "highContrast", false);
        QTRY_COMPARE(told.size(), 2);
        QTest::qWait(20);
        QCOMPARE(told.size(), 2);
        QCOMPARE(told.at(0).at(1), u"accent-color"_s);
        QCOMPARE(told.at(1).at(1), u"color-scheme"_s);
        QCOMPARE(told.at(1).at(2).value<QDBusVariant>().variant(), 1U);
    }
};

QTEST_MAIN(PortalSettingsTest)
#include "tst_portal_settings.moc"
