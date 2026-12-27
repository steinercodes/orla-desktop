#include "display_keeper.h"

#include <KScreen/Config>
#include <KScreen/Mode>
#include <KScreen/Output>
#include <KScreen/Screen>

#include <QtTest>

using namespace Orla;
using namespace Qt::StringLiterals;

// Simulated monitors: a nested compositor has only one size and one rate for each of its own.
class DisplaysTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void init();
    void showsWhatTheyCan();
    void twoOfTheSameModel();
    void choosesTheRate();
    void theOthersGiveWay();
    void turns();
    void goesToAnotherPlace();
    void showsTheSame();
    void turnsOnAndOff();
    void neverTheLastOne();
    void countsFromZero();
    void refusesWhatIsNotThere_data();
    void refusesWhatIsNotThere();
    void goesBackOnItsOwn();
    void staysWhenThePersonSaysSo();
    void twoChangesGoBackTogether();
    void unpluggedInTheMeantime();
    void unpluggedAndBack();
    void withoutRisk();
    void asItAlreadyIs();
    void afterAnError();

private:
    static KScreen::OutputPtr monitor(int id, const QString &name, const QString &model, QPoint place)
    {
        const KScreen::OutputPtr output(new KScreen::Output);
        KScreen::ModeList modes;
        const auto add = [&modes](const QString &mode, QSize size, float rate) {
            const KScreen::ModePtr one(new KScreen::Mode);
            one->setId(mode);
            one->setSize(size);
            one->setRefreshRate(rate);
            modes.insert(mode, one);
        };
        add(u"1"_s, {2560, 1440}, 59.951F);
        add(u"2"_s, {2560, 1440}, 143.973F);
        add(u"3"_s, {1920, 1080}, 60);
        add(u"4"_s, {1920, 1080}, 59.94F);
        add(u"5"_s, {1920, 1080}, 143.973F);
        add(u"6"_s, {1280, 720}, 60);
        add(u"7"_s, {1280, 720}, 60); // Another timing of the same.
        output->setId(id);
        output->setName(name);
        output->setVendor(u"Orla"_s);
        output->setModel(model);
        output->setConnected(true);
        output->setModes(modes);
        output->setPreferredModes({u"2"_s});
        output->setCurrentModeId(u"2"_s);
        output->setPos(place);
        output->setScale(1);
        output->setCapabilities(KScreen::Output::Capability::Disable);
        output->setEnabled(true);
        output->setPriority(id);
        return output;
    }
    [[nodiscard]] ScreenAccess access()
    {
        return {.read = [this](QObject *, const auto &answer) { answer(m_config, QString()); },
                .write =
                    [this](QObject *, const KScreen::ConfigPtr &config, const auto &answer) {
                        m_writes.append(config);
                        if (m_error.isEmpty()) {
                            m_config->apply(config);
                        }
                        answer(m_error);
                    }};
    }
    [[nodiscard]] DisplayInfo one(const QString &id) const
    {
        const QList<DisplayInfo> all = displaysOf(m_config);
        const auto found = std::ranges::find(all, id, &DisplayInfo::id);
        return found == all.end() ? DisplayInfo() : *found;
    }
    [[nodiscard]] KScreen::OutputPtr named(const QString &id) const
    {
        const KScreen::OutputList all = m_config->outputs();
        return *std::ranges::find(all, id, &KScreen::Output::name);
    }
    void apply(const QString &id, const QString &what, const QVariant &value)
    {
        const KScreen::ConfigPtr next = withChange(m_config, {.id = id, .what = what, .value = value});
        QVERIFY(next);
        m_config = next;
    }

    KScreen::ConfigPtr m_config;
    QString m_error;
    QList<KScreen::ConfigPtr> m_writes;
};

void DisplaysTest::init()
{
    m_config = KScreen::ConfigPtr::create();
    const KScreen::ScreenPtr screen(new KScreen::Screen);
    screen->setMaxActiveOutputsCount(4);
    m_config->setScreen(screen);
    m_config->addOutput(monitor(1, u"DP-1"_s, u"A 27"_s, {0, 0}));
    m_config->addOutput(monitor(2, u"HDMI-A-1"_s, u"B 24"_s, {2560, 0}));
    m_error.clear();
    m_writes.clear();
}

void DisplaysTest::showsWhatTheyCan()
{
    const DisplayInfo display = one(u"DP-1"_s);
    QCOMPARE(display.name, u"Orla A 27"_s);
    QVERIFY(display.on && display.primary);
    QVERIFY(!one(u"HDMI-A-1"_s).primary);
    QCOMPARE(display.size, u"2560x1440"_s);
    QCOMPARE(display.sizes, QStringList({u"2560x1440"_s, u"1920x1080"_s, u"1280x720"_s}));
    QCOMPARE(display.rate, 143.97);
    QCOMPARE(display.rates, QList({143.97, 59.95}));
    // No more than what leaves room for the settings.
    QCOMPARE(display.scales, QList({100, 125, 150, 175, 200, 225, 250, 300}));
    QCOMPARE(display.place, u"left:HDMI-A-1"_s);
    QCOMPARE(one(u"HDMI-A-1"_s).place, u"right:DP-1"_s);
    // KWin chose this one by itself.
    m_config->output(1)->setScale(1.35);
    QCOMPARE(one(u"DP-1"_s).scale, 135);
    QCOMPARE(one(u"DP-1"_s).scales.sliced(0, 4), QList({100, 125, 135, 150}));
}

void DisplaysTest::twoOfTheSameModel()
{
    m_config->output(2)->setModel(u"A 27"_s);
    QCOMPARE(one(u"DP-1"_s).name, u"Orla A 27 (DP-1)"_s);
    QCOMPARE(one(u"HDMI-A-1"_s).name, u"Orla A 27 (HDMI-A-1)"_s);
}

void DisplaysTest::choosesTheRate()
{
    // The same rate when the other size has it.
    apply(u"DP-1"_s, u"size"_s, u"1920x1080"_s);
    QCOMPARE(one(u"DP-1"_s).rate, 143.97);
    QCOMPARE(one(u"DP-1"_s).rates, QList({143.97, 60., 59.94}));
    apply(u"DP-1"_s, u"rate"_s, 59.94);
    QCOMPARE(m_config->output(1)->currentModeId(), u"4"_s);
    // And otherwise the fastest one.
    apply(u"DP-1"_s, u"size"_s, u"2560x1440"_s);
    QCOMPARE(one(u"DP-1"_s).rate, 143.97);
    apply(u"DP-1"_s, u"size"_s, u"1280x720"_s);
    QCOMPARE(one(u"DP-1"_s).rates, QList({60.}));
}

void DisplaysTest::theOthersGiveWay()
{
    apply(u"DP-1"_s, u"scale"_s, 200);
    QCOMPARE(m_config->output(2)->pos(), QPoint(1280, 0));
    apply(u"DP-1"_s, u"size"_s, u"1920x1080"_s);
    QCOMPARE(m_config->output(2)->pos(), QPoint(960, 0));
    apply(u"DP-1"_s, u"scale"_s, 100);
    QCOMPARE(m_config->output(2)->pos(), QPoint(1920, 0));
}

void DisplaysTest::turns()
{
    apply(u"DP-1"_s, u"rotation"_s, 90);
    QCOMPARE(one(u"DP-1"_s).rotation, 90);
    QCOMPARE(m_config->output(2)->pos(), QPoint(1440, 0));
    apply(u"DP-1"_s, u"rotation"_s, 0);
    QCOMPARE(m_config->output(2)->pos(), QPoint(2560, 0));
}

void DisplaysTest::goesToAnotherPlace()
{
    apply(u"HDMI-A-1"_s, u"place"_s, u"left:DP-1"_s);
    QCOMPARE(m_config->output(2)->pos(), QPoint(0, 0));
    QCOMPARE(m_config->output(1)->pos(), QPoint(2560, 0));
    QCOMPARE(one(u"HDMI-A-1"_s).place, u"left:DP-1"_s);
    apply(u"HDMI-A-1"_s, u"place"_s, u"above:DP-1"_s);
    QCOMPARE(m_config->output(1)->pos(), QPoint(0, 1440));
    apply(u"HDMI-A-1"_s, u"primary"_s, true);
    QVERIFY(one(u"HDMI-A-1"_s).primary && !one(u"DP-1"_s).primary);
}

void DisplaysTest::showsTheSame()
{
    apply(u"HDMI-A-1"_s, u"place"_s, u"same:DP-1"_s);
    QCOMPARE(one(u"HDMI-A-1"_s).place, u"same:DP-1"_s);
    QCOMPARE(m_config->output(2)->pos(), m_config->output(1)->pos());
    // Not one of the other as well, and not the main one.
    QVERIFY(!withChange(m_config, {.id = u"DP-1"_s, .what = u"place"_s, .value = u"same:HDMI-A-1"_s}));
    QVERIFY(!withChange(m_config, {.id = u"HDMI-A-1"_s, .what = u"primary"_s, .value = true}));
    // What was turned off has nothing to show any more.
    apply(u"HDMI-A-1"_s, u"place"_s, u"right:DP-1"_s);
    QCOMPARE(one(u"HDMI-A-1"_s).place, u"right:DP-1"_s);
    QCOMPARE(m_config->output(2)->pos(), QPoint(2560, 0));
}

void DisplaysTest::turnsOnAndOff()
{
    apply(u"DP-1"_s, u"on"_s, false);
    QVERIFY(!one(u"DP-1"_s).on);
    QVERIFY(one(u"HDMI-A-1"_s).primary);
    QCOMPARE(m_config->output(2)->pos(), QPoint(0, 0));
    apply(u"DP-1"_s, u"on"_s, true);
    QVERIFY(one(u"DP-1"_s).on && !one(u"DP-1"_s).primary);
    QCOMPARE(one(u"DP-1"_s).place, u"right:HDMI-A-1"_s);
}

void DisplaysTest::neverTheLastOne()
{
    apply(u"DP-1"_s, u"on"_s, false);
    QVERIFY(!withChange(m_config, {.id = u"HDMI-A-1"_s, .what = u"on"_s, .value = false}));
    // Nor one that does not let the computer do it.
    init();
    m_config->output(1)->setCapabilities({});
    QVERIFY(!one(u"DP-1"_s).turnsOff);
    QVERIFY(!withChange(m_config, {.id = u"DP-1"_s, .what = u"on"_s, .value = false}));
    // The same picture twice is only one, and the copy can go.
    init();
    apply(u"HDMI-A-1"_s, u"place"_s, u"same:DP-1"_s);
    QVERIFY(!withChange(m_config, {.id = u"DP-1"_s, .what = u"on"_s, .value = false}));
    QVERIFY(withChange(m_config, {.id = u"HDMI-A-1"_s, .what = u"on"_s, .value = false}));
}

// As KWin begins.
void DisplaysTest::countsFromZero()
{
    m_config->output(1)->setPriority(1);
    m_config->output(2)->setPriority(0);
    QVERIFY(one(u"HDMI-A-1"_s).primary && !one(u"DP-1"_s).primary);
    apply(u"DP-1"_s, u"primary"_s, true);
    QVERIFY(one(u"DP-1"_s).primary && !one(u"HDMI-A-1"_s).primary);
    QVERIFY(one(u"DP-1"_s).on && one(u"HDMI-A-1"_s).on);
    init();
    m_config->output(1)->setPriority(0);
    m_config->output(2)->setPriority(1);
    apply(u"HDMI-A-1"_s, u"on"_s, false);
    QVERIFY(one(u"DP-1"_s).on && one(u"DP-1"_s).primary);
}

void DisplaysTest::refusesWhatIsNotThere_data()
{
    QTest::addColumn<QString>("id");
    QTest::addColumn<QString>("what");
    QTest::addColumn<QVariant>("value");
    QTest::newRow("monitor") << u"DP-9"_s << u"scale"_s << QVariant(100);
    QTest::newRow("change") << u"DP-1"_s << u"color"_s << QVariant(1);
    QTest::newRow("size") << u"DP-1"_s << u"size"_s << QVariant(u"9999x9999"_s);
    QTest::newRow("rate") << u"DP-1"_s << u"rate"_s << QVariant(240.);
    QTest::newRow("scale") << u"DP-1"_s << u"scale"_s << QVariant(5000);
    QTest::newRow("no scale") << u"DP-1"_s << u"scale"_s << QVariant(u"none"_s);
    QTest::newRow("rotation") << u"DP-1"_s << u"rotation"_s << QVariant(45);
    QTest::newRow("place") << u"DP-1"_s << u"place"_s << QVariant(u"inside:HDMI-A-1"_s);
    QTest::newRow("itself") << u"DP-1"_s << u"place"_s << QVariant(u"left:DP-1"_s);
    QTest::newRow("no place") << u"DP-1"_s << u"place"_s << QVariant(u"left"_s);
}

void DisplaysTest::refusesWhatIsNotThere()
{
    QFETCH(QString, id);
    QFETCH(QString, what);
    QFETCH(QVariant, value);
    Displays displays(nullptr, access());
    DisplayKeeper keeper(&displays, access());
    QVERIFY(!keeper.Change(id, what, QDBusVariant(value)));
    QVERIFY(m_writes.isEmpty());
}

void DisplaysTest::goesBackOnItsOwn()
{
    Displays displays(nullptr, access());
    DisplayKeeper keeper(&displays, access());
    QVERIFY(keeper.Change(u"DP-1"_s, u"scale"_s, QDBusVariant(200)));
    QVERIFY(keeper.isWaiting());
    QCOMPARE(keeper.seconds(), 15);
    QCOMPARE(one(u"DP-1"_s).scale, 200);
    QTRY_COMPARE(keeper.seconds(), 13);
    QTRY_VERIFY_WITH_TIMEOUT(!keeper.isWaiting(), 16'000);
    QCOMPARE(one(u"DP-1"_s).scale, 100);
    QCOMPARE(m_config->output(2)->pos(), QPoint(2560, 0));
}

void DisplaysTest::staysWhenThePersonSaysSo()
{
    Displays displays(nullptr, access());
    DisplayKeeper keeper(&displays, access());
    QVERIFY(keeper.Change(u"DP-1"_s, u"rotation"_s, QDBusVariant(180)));
    keeper.keep();
    QVERIFY(!keeper.isWaiting());
    keeper.undo();
    QCOMPARE(m_writes.size(), 1);
    QCOMPARE(one(u"DP-1"_s).rotation, 180);
}

void DisplaysTest::twoChangesGoBackTogether()
{
    Displays displays(nullptr, access());
    DisplayKeeper keeper(&displays, access());
    QVERIFY(keeper.Change(u"DP-1"_s, u"scale"_s, QDBusVariant(150)));
    QVERIFY(keeper.Change(u"DP-1"_s, u"size"_s, QDBusVariant(u"1920x1080"_s)));
    keeper.undo();
    QCOMPARE(one(u"DP-1"_s).scale, 100);
    QCOMPARE(one(u"DP-1"_s).size, u"2560x1440"_s);
}

// The one that changed is not there any more when the time is over.
void DisplaysTest::unpluggedInTheMeantime()
{
    Displays displays(nullptr, access());
    DisplayKeeper keeper(&displays, access());
    QVERIFY(keeper.Change(u"HDMI-A-1"_s, u"scale"_s, QDBusVariant(200)));
    QVERIFY(keeper.isWaiting());
    const QList<int> all = m_config->outputs().keys();
    displays.config()->removeOutput(all.last());
    keeper.undo();
    QVERIFY(!keeper.isWaiting());
    QCOMPARE(m_writes.last()->outputs().keys(), all.first(all.size() - 1));
}

// A monitor that the person turned off and on, because it had no picture. The compositor gives it another number.
void DisplaysTest::unpluggedAndBack()
{
    Displays displays(nullptr, access());
    DisplayKeeper keeper(&displays, access());
    const auto comesBack = [this](int number, const QString &mode) {
        const KScreen::OutputPtr old = named(u"HDMI-A-1"_s);
        const QPoint place = old->pos();
        m_config->removeOutput(old->id());
        const KScreen::OutputPtr other = monitor(number, u"HDMI-A-1"_s, u"B 24"_s, place);
        other->setCurrentModeId(mode);
        return other;
    };
    const QString before = one(u"HDMI-A-1"_s).size;
    QVERIFY(keeper.Change(u"HDMI-A-1"_s, u"size"_s, QDBusVariant(u"1280x720"_s)));
    QCOMPARE(one(u"HDMI-A-1"_s).size, u"1280x720"_s);
    m_config->addOutput(comesBack(7, u"6"_s));
    keeper.undo();
    QCOMPARE(one(u"HDMI-A-1"_s).size, before);
    QCOMPARE(one(u"HDMI-A-1"_s).rate, 143.97);

    // It is only there again after the time is over.
    QVERIFY(keeper.Change(u"HDMI-A-1"_s, u"size"_s, QDBusVariant(u"1280x720"_s)));
    const KScreen::OutputPtr later = comesBack(8, u"6"_s);
    keeper.undo();
    QVERIFY(one(u"HDMI-A-1"_s).id.isEmpty());
    const qsizetype writes = m_writes.size();
    m_config->addOutput(later);
    Q_EMIT displays.changed();
    QCOMPARE(m_writes.size(), writes + 1);
    QCOMPARE(one(u"HDMI-A-1"_s).size, before);
    Q_EMIT displays.changed();
    QCOMPARE(m_writes.size(), writes + 1);
}

void DisplaysTest::withoutRisk()
{
    Displays displays(nullptr, access());
    DisplayKeeper keeper(&displays, access());
    QVERIFY(keeper.Change(u"HDMI-A-1"_s, u"primary"_s, QDBusVariant(true)));
    QVERIFY(keeper.Change(u"HDMI-A-1"_s, u"place"_s, QDBusVariant(u"left:DP-1"_s)));
    QVERIFY(!keeper.isWaiting());
    // Nothing of its own is on that monitor afterwards.
    QVERIFY(keeper.Change(u"HDMI-A-1"_s, u"place"_s, QDBusVariant(u"same:DP-1"_s)));
    QVERIFY(keeper.isWaiting());
}

// Whoever chooses in the list what was already chosen is not asked anything (found in the virtual machine, spec 0037).
void DisplaysTest::asItAlreadyIs()
{
    Displays displays(nullptr, access());
    DisplayKeeper keeper(&displays, access());
    QVERIFY(keeper.Change(u"DP-1"_s, u"size"_s, QDBusVariant(u"2560x1440"_s)));
    QVERIFY(keeper.Change(u"DP-1"_s, u"scale"_s, QDBusVariant(100)));
    QVERIFY(keeper.Change(u"DP-1"_s, u"on"_s, QDBusVariant(true)));
    QVERIFY(m_writes.isEmpty());
    QVERIFY(!keeper.isWaiting());
}

void DisplaysTest::afterAnError()
{
    Displays displays(nullptr, access());
    DisplayKeeper keeper(&displays, access());
    const QSignalSpy failed(&keeper, &DisplayKeeper::failed);
    m_error = u"No"_s;
    QTest::ignoreMessage(QtWarningMsg, "The monitors did not change: \"No\"");
    QVERIFY(keeper.Change(u"DP-1"_s, u"scale"_s, QDBusVariant(200)));
    QCOMPARE(failed.count(), 1);
    QVERIFY(!keeper.isWaiting());
    QCOMPARE(one(u"DP-1"_s).scale, 100);
}

QTEST_GUILESS_MAIN(DisplaysTest)

#include "tst_displays.moc"
