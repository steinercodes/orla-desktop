#include <QColor>
#include <QQmlEngine>
#include <QTest>

#include <memory>

using namespace Qt::StringLiterals;

// Checks the glass rule of qml/Orla/Theme.qml against design/orla-core.js.
class GlassRuleTest : public QObject
{
    Q_OBJECT

private slots:
    void frameFollowsCapabilityAndPreferences_data()
    {
        QTest::addColumn<QVariantMap>("settings");
        QTest::addColumn<double>("effective");
        QTest::addColumn<QColor>("frame");

        const QColor light(0xe8, 0xf0, 0xf0);
        const QColor darkFrame(0x16, 0x22, 0x27);
        const auto translucent = [](QColor color, double alpha) {
            color.setAlphaF(static_cast<float>(alpha));
            return color;
        };
        const QVariantMap normal{{u"blurAvailable"_s, true}, {u"glassAmount"_s, 62},   {u"dark"_s, false},
                                 {u"highContrast"_s, false}, {u"powerSaving"_s, false}};
        const auto with = [&](const QVariantMap &changes) {
            QVariantMap result = normal;
            result.insert(changes);
            return result;
        };

        QTest::newRow("glass 62") << normal << .62 << translucent(light, 1 - .62 * .46);
        QTest::newRow("glass 62, dark") << with({{u"dark"_s, true}}) << .62 << translucent(darkFrame, 1 - .62 * .42);
        QTest::newRow("glass 0") << with({{u"glassAmount"_s, 0}}) << 0. << QColor(0xe6, 0xee, 0xee);
        QTest::newRow("power saving") << with({{u"powerSaving"_s, true}}) << 0. << QColor(0xe6, 0xee, 0xee);
        QTest::newRow("high contrast") << with({{u"highContrast"_s, true}}) << 0. << light;
        QTest::newRow("no blur") << with({{u"blurAvailable"_s, false}}) << 0. << QColor(0xe6, 0xee, 0xee);
        QTest::newRow("no blur, dark") << with({{u"blurAvailable"_s, false}, {u"dark"_s, true}}) << 0.
                                       << QColor(0x17, 0x24, 0x2a);
    }

    void frameFollowsCapabilityAndPreferences()
    {
        QFETCH(QVariantMap, settings);
        QFETCH(double, effective);
        QFETCH(QColor, frame);

        QQmlEngine engine;
        engine.addImportPath(QStringLiteral(ORLA_QML_DIR));
        auto *theme = engine.singletonInstance<QObject *>("Orla", "Theme");
        QVERIFY(theme);
        for (auto setting = settings.begin(); setting != settings.end(); ++setting) {
            QVERIFY(theme->setProperty(qPrintable(setting.key()), setting.value()));
        }
        QCOMPARE(theme->property("effectiveGlass").toDouble(), effective);
        const QColor actual = theme->property("frame").value<QColor>();
        QCOMPARE(actual.name(QColor::HexRgb), frame.name(QColor::HexRgb));
        QVERIFY(std::abs(actual.alphaF() - frame.alphaF()) < 0.005F);
    }
};

QTEST_MAIN(GlassRuleTest)

#include "tst_glass_rule.moc"
