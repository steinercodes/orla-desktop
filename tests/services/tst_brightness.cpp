#include "brightness.h"

#include <KScreen/ConfigMonitor>
#include <KScreen/Output>

#include <QtTest>

using namespace Orla;
using namespace Qt::StringLiterals;

// Simulated monitors, because no compositor inside a window has one whose brightness can change.
class BrightnessTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void init();
    void showsOnlyThoseThatCanChange();
    void inTheOrderOfTheSettings();
    void changesOne();
    void sendsOneAfterTheOther();
    void staysAboveTheLeast();
    void followsAnotherProgram();
    void returnsAfterAnError();
    void withoutMonitors();

private:
    static KScreen::OutputPtr monitor(int id, const QString &name, double brightness, bool changes)
    {
        const KScreen::OutputPtr output(new KScreen::Output);
        output->setId(id);
        output->setName(name);
        output->setConnected(true);
        output->setEnabled(true);
        output->setBrightness(brightness);
        output->setCapabilities(changes ? KScreen::Output::Capability::BrightnessControl
                                        : KScreen::Output::Capabilities());
        return output;
    }
    [[nodiscard]] ScreenAccess access()
    {
        return {.read = [this](QObject *, const auto &answer) { answer(m_config, m_error); },
                .write =
                    [this](QObject *, const KScreen::ConfigPtr &config, const auto &answer) {
                        m_sent.append(qRound(config->output(1)->brightness() * 100));
                        m_answers.append(answer);
                    }};
    }
    void answer(const QString &error = {})
    {
        m_answers.takeFirst()(error);
    }

    KScreen::ConfigPtr m_config;
    QString m_error;
    QList<int> m_sent;
    QList<std::function<void(const QString &)>> m_answers;
};

void BrightnessTest::init()
{
    m_config = KScreen::ConfigPtr::create();
    m_config->addOutput(monitor(1, u"DP-1"_s, .6, true));
    m_config->addOutput(monitor(2, u"HDMI-A-1"_s, 1, false));
    m_error.clear();
    m_sent.clear();
    m_answers.clear();
}

void BrightnessTest::showsOnlyThoseThatCanChange()
{
    const Brightness brightness(nullptr, access());
    QCOMPARE(brightness.count(), 1);
    QCOMPARE(brightness.of(u"DP-1"_s), 60);
    QCOMPARE(brightness.of(u"HDMI-A-1"_s), -1);
    QCOMPARE(brightness.of(u"DP-9"_s), -1);
    // The keys act on the monitor with the window, or on the one that can.
    QCOMPARE(brightness.nearest(u"DP-1"_s), u"DP-1"_s);
    QCOMPARE(brightness.nearest(u"HDMI-A-1"_s), u"DP-1"_s);
}

// The compositor gives them numbers without an order. Two of the same model are told apart by their connectors.
void BrightnessTest::inTheOrderOfTheSettings()
{
    m_config = KScreen::ConfigPtr::create();
    for (const auto &[id, name, model] : {std::tuple(1, u"HDMI-A-1"_s, u"B 24"_s), std::tuple(2, u"DP-2"_s, u"A 27"_s),
                                          std::tuple(3, u"DP-1"_s, u"A 27"_s)}) {
        const KScreen::OutputPtr output = monitor(id, name, .5, true);
        output->setModel(model);
        m_config->addOutput(output);
    }
    const Brightness brightness(nullptr, access());
    QStringList names;
    std::ranges::transform(brightness.lights(), std::back_inserter(names), &ScreenLight::name);
    QCOMPARE(names, QStringList({u"A 27 (DP-1)"_s, u"A 27 (DP-2)"_s, u"B 24"_s}));
}

void BrightnessTest::changesOne()
{
    Brightness brightness(nullptr, access());
    QSignalSpy changed(&brightness, &Brightness::changed);
    brightness.set(u"DP-1"_s, 35);
    // At once, and not when the compositor has answered.
    QCOMPARE(brightness.of(u"DP-1"_s), 35);
    QCOMPARE(changed.count(), 1);
    QCOMPARE(m_sent, QList{35});
    QCOMPARE(m_config->output(2)->brightness(), 1.);
    answer();
    QCOMPARE(brightness.of(u"DP-1"_s), 35);
    QCOMPARE(changed.count(), 1);
    brightness.set(u"HDMI-A-1"_s, 35);
    brightness.set(u"DP-9"_s, 35);
    QCOMPARE(m_sent, QList{35});
}

void BrightnessTest::sendsOneAfterTheOther()
{
    Brightness brightness(nullptr, access());
    for (int percent = 59; percent >= 40; --percent) {
        brightness.set(u"DP-1"_s, percent);
    }
    // A slider that moves does not leave a queue behind.
    QCOMPARE(m_sent, QList{59});
    answer();
    QCOMPARE(m_sent, (QList{59, 40}));
    answer();
    QVERIFY(m_answers.isEmpty());
    QCOMPARE(brightness.of(u"DP-1"_s), 40);
}

void BrightnessTest::staysAboveTheLeast()
{
    Brightness brightness(nullptr, access());
    brightness.set(u"DP-1"_s, 0);
    QCOMPARE(brightness.of(u"DP-1"_s), Brightness::least);
    answer();
    brightness.set(u"DP-1"_s, 400);
    QCOMPARE(brightness.of(u"DP-1"_s), 100);
}

void BrightnessTest::followsAnotherProgram()
{
    const Brightness brightness(nullptr, access());
    // What libkscreen does with the configuration that it was given, when the compositor has another one.
    const auto tell = [] { Q_EMIT KScreen::ConfigMonitor::instance()->configurationChanged(); };
    m_config->output(1)->setBrightness(.8);
    tell();
    QCOMPARE(brightness.of(u"DP-1"_s), 80);
    m_config->output(2)->setCapabilities(KScreen::Output::Capability::BrightnessControl);
    m_config->removeOutput(1);
    tell();
    QCOMPARE(brightness.of(u"DP-1"_s), -1);
    QCOMPARE(brightness.of(u"HDMI-A-1"_s), 100);
}

void BrightnessTest::returnsAfterAnError()
{
    Brightness brightness(nullptr, access());
    brightness.set(u"DP-1"_s, 35);
    m_config->output(1)->setBrightness(.6); // What the compositor still has.
    QTest::ignoreMessage(QtWarningMsg, "The brightness did not change: \"no\"");
    answer(u"no"_s);
    QCOMPARE(brightness.of(u"DP-1"_s), 60);
    brightness.set(u"DP-1"_s, 50);
    QCOMPARE(m_sent, (QList{35, 50}));
}

void BrightnessTest::withoutMonitors()
{
    m_config.reset();
    m_error = u"no compositor"_s;
    QTest::ignoreMessage(QtWarningMsg, "No brightness: \"no compositor\"");
    Brightness brightness(nullptr, access());
    QCOMPARE(brightness.count(), 0);
    QCOMPARE(brightness.nearest(u"DP-1"_s), QString());
    brightness.set(u"DP-1"_s, 50);
    QVERIFY(m_sent.isEmpty());
}

QTEST_GUILESS_MAIN(BrightnessTest)

#include "tst_brightness.moc"
