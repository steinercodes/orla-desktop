#include "simulated_services.h"
#include "sound.h"
#include "sound_effects.h"
#include "sound_preferences.h"
#include "sound_server.h"

#include <KSharedConfig>

#include <cmath>
#include <memory>

using namespace Orla;
using namespace Qt::StringLiterals;
using Target = SoundServer::Target;

namespace
{
const QString speakers = u"orla.speakers"_s;
const QString monitor = u"orla.monitor"_s;
const QString microphone = u"orla.microphone"_s;

SoundDevice device(const QList<SoundDevice> &devices, const QString &id)
{
    const auto found = std::ranges::find(devices, id, &SoundDevice::id);
    return found == devices.end() ? SoundDevice{} : *found;
}

float loudest(const QByteArray &samples)
{
    float result = 0;
    for (qsizetype i = 0; i + static_cast<qsizetype>(sizeof(float)) <= samples.size(); i += sizeof(float)) {
        float value = 0;
        memcpy(&value, samples.constData() + i, sizeof value);
        result = std::max(result, std::abs(value));
    }
    return result;
}
} // namespace

class SoundTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase();
    void init();
    void cleanup();
    void preferences();
    void damagedPreferences();
    void effects();
    void readsTheServer();
    void followsOtherPrograms();
    void changesDevices();
    void goesAboveTheUsual();
    void changesPrograms();
    void programsHaveTheNameOfTheirApplication();
    void keepsTheBalance();
    void manyChanges();
    void devicesComeAndGo();
    void computerWithoutAnyDevice();
    void phonesThatLeave();
    void serverComesBack();
    void serverThatDoesNotAnswer();
    void meter();
    void plays();
    void playsWhatThePersonWants();

private:
    [[nodiscard]] SoundDevice output(const QString &id = speakers) const
    {
        return device(m_sound->state().outputs, id);
    }
    // A program that plays nothing but silence.
    std::unique_ptr<QProcess> program(const QString &name, const QString &source = u"/dev/zero"_s);

    std::unique_ptr<SimulatedServices> m_services;
    std::unique_ptr<SoundServer> m_sound;
};

void SoundTest::initTestCase()
{
    m_services = std::make_unique<SimulatedServices>();
}

void SoundTest::init()
{
    SimulatedServices::pactl({u"set-default-sink"_s, speakers});
    for (const QString &name : {speakers, monitor}) {
        SimulatedServices::pactl({u"set-sink-volume"_s, name, u"60%"_s});
        SimulatedServices::pactl({u"set-sink-mute"_s, name, u"0"_s});
    }
    m_sound = std::make_unique<SoundServer>();
    QTRY_VERIFY(m_sound->state().available);
    QTRY_COMPARE(output().volume, 60);
}

void SoundTest::cleanup()
{
    m_sound.reset();
}

std::unique_ptr<QProcess> SoundTest::program(const QString &name, const QString &source)
{
    auto process = std::make_unique<QProcess>();
    process->setStandardInputFile(source);
    process->start(u"pacat"_s, {u"--raw"_s, u"--latency-msec=40"_s, u"--property=application.name="_s + name,
                                u"--property=application.icon_name=firefox"_s});
    process->waitForStarted();
    return process;
}

void SoundTest::preferences()
{
    const auto config = KSharedConfig::openConfig(QString(), KConfig::SimpleConfig);
    StoredValues<SoundPreferences> stored(config, u"Sound"_s);
    QCOMPARE(stored.values(), SoundPreferences{});
    QVERIFY(stored.values().isFlat());
    const SoundPreferences other{.equalizer = {7, 4, 0, 0, -12},
                                 .mono = true,
                                 .effects = false,
                                 .timbre = u"wood"_s,
                                 .effectsVolume = 0,
                                 .silenced = {u"open"_s, u"trash"_s},
                                 .amplified = true};
    QVERIFY(stored.save(other));
    QVERIFY(stored.reload());
    QCOMPARE(StoredValues<SoundPreferences>(config, u"Sound"_s).values(), other);
    SoundPreferences wrong = other;
    wrong.equalizer[0] = 13;
    QVERIFY(!stored.save(wrong));
    QCOMPARE(stored.values(), other);
    wrong = other;
    wrong.silenced = {u"open"_s, u"nothing"_s};
    QVERIFY(!stored.save(wrong));
}

void SoundTest::damagedPreferences()
{
    const auto config = KSharedConfig::openConfig(QString(), KConfig::SimpleConfig);
    KConfigGroup group = config->group(u"Sound"_s);
    for (const QString &text : {u"1,2,3,4"_s, u"1,2,3,4,x"_s, u"1,2,3,4,99"_s, u"1,2,3,4,5,6"_s, u""_s}) {
        group.writeEntry("Equalizer", text);
        group.writeEntry("Timbre", u"water; rm"_s);
        group.writeEntry("EffectsVolume", u"101"_s);
        group.writeEntry("Amplified", u"150"_s);
        group.writeEntry("Silenced", u"all;,"_s);
        QCOMPARE(SoundPreferences::read(group), SoundPreferences{});
    }
    // What is known of a list stays, each once.
    group.writeEntry("Silenced", u"trash,open,gone,trash"_s);
    QCOMPARE(SoundPreferences::read(group).silenced, (QStringList{u"open"_s, u"trash"_s}));
}

void SoundTest::effects()
{
    QCOMPARE(soundEffects(), (QStringList{u"alarm"_s, u"enter"_s, u"link"_s, u"notice"_s, u"open"_s, u"refused"_s,
                                          u"trash"_s, u"unlink"_s, u"volume"_s}));
    const QStringList names = soundEffects();
    for (const QString &name : names) {
        for (const QString &timbre : {u"water"_s, u"wood"_s, u"crystal"_s}) {
            const QByteArray samples = soundEffect(name, timbre);
            QCOMPARE_GT(loudest(samples), 0.05F);
            QCOMPARE_LT(loudest(samples), 0.4F);
            // It ends in silence, without a click.
            QCOMPARE_LT(loudest(samples.last(200 * sizeof(float))), 0.001F);
        }
        QVERIFY(soundEffect(name, u"water"_s) != soundEffect(name, u"wood"_s));
    }
    // 90 milliseconds, and what is left for its end.
    QCOMPARE(soundEffect(u"volume"_s, u"water"_s).size(), static_cast<qsizetype>(0.11 * 48'000) * 4);
    QVERIFY(soundEffect(u"nothing"_s, u"water"_s).isEmpty());
}

void SoundTest::readsTheServer()
{
    const SoundState &state = m_sound->state();
    QCOMPARE(state.outputs.size(), 2);
    QCOMPARE(output().name, u"Alto-falantes (simulados)"_s);
    QCOMPARE(output().kind, u"computer"_s);
    QVERIFY(output().inUse);
    QVERIFY(output().hasBalance);
    QCOMPARE(output(monitor).kind, u"screen"_s);
    QVERIFY(!output(monitor).inUse);
    // The outputs are not listed as inputs.
    QCOMPARE(state.inputs.size(), 1);
    QCOMPARE(state.inputs.first().id, microphone);
    QVERIFY(!state.inputs.first().hasBalance);
    QCOMPARE(state.programs.size(), 0);
}

void SoundTest::followsOtherPrograms()
{
    SimulatedServices::pactl({u"set-sink-volume"_s, speakers, u"35%"_s});
    QTRY_COMPARE(output().volume, 35);
    SimulatedServices::pactl({u"set-sink-mute"_s, speakers, u"1"_s});
    QTRY_VERIFY(output().muted);
    QCOMPARE(output().volume, 35);
    SimulatedServices::pactl({u"set-sink-volume"_s, speakers, u"30%"_s, u"60%"_s});
    QTRY_COMPARE(output().volume, 60);
    QCOMPARE(output().balance, 50);
    SimulatedServices::pactl({u"set-default-sink"_s, monitor});
    QTRY_VERIFY(output(monitor).inUse);
    QVERIFY(!output().inUse);
    // More than Orla itself allows.
    SimulatedServices::pactl({u"set-sink-volume"_s, monitor, u"130%"_s});
    QTRY_COMPARE(output(monitor).volume, 130);
}

void SoundTest::changesDevices()
{
    m_sound->setVolume(Target::Output, speakers, 25);
    // What the person sees does not wait for the server.
    QCOMPARE(output().volume, 25);
    QTRY_COMPARE(SimulatedServices::volumes(SimulatedServices::find(u"sinks"_s, speakers)), (QList{25, 25}));
    m_sound->setMuted(Target::Output, speakers, true);
    QTRY_VERIFY(SimulatedServices::find(u"sinks"_s, speakers)["mute"_L1].toBool());
    m_sound->setMuted(Target::Output, speakers, false);
    m_sound->setVolume(Target::Output, speakers, 180);
    QTRY_COMPARE(SimulatedServices::volumes(SimulatedServices::find(u"sinks"_s, speakers)), (QList{150, 150}));
    QVERIFY(!SimulatedServices::find(u"sinks"_s, speakers)["mute"_L1].toBool());
    // Only an output goes above 100%.
    m_sound->setVolume(Target::Input, microphone, 180);
    QTRY_COMPARE(SimulatedServices::volumes(SimulatedServices::find(u"sources"_s, microphone)), (QList{100}));
    m_sound->setVolume(Target::Input, microphone, 42);
    QTRY_COMPARE(SimulatedServices::volumes(SimulatedServices::find(u"sources"_s, microphone)), (QList{42}));
    m_sound->setMuted(Target::Input, microphone, true);
    QTRY_VERIFY(SimulatedServices::find(u"sources"_s, microphone)["mute"_L1].toBool());
    m_sound->setMuted(Target::Input, microphone, false);
    m_sound->use(Target::Output, monitor);
    QTRY_COMPARE(SimulatedServices::pactl({u"get-default-sink"_s}), monitor.toUtf8());
    QTRY_VERIFY(output(monitor).inUse);
    // Nothing happens with a device that does not exist.
    m_sound->setVolume(Target::Output, u"nothing"_s, 10);
    m_sound->setVolume(Target::Output, monitor, 11);
    QTRY_COMPARE(SimulatedServices::volumes(SimulatedServices::find(u"sinks"_s, monitor)), (QList{11, 11}));
}

void SoundTest::goesAboveTheUsual()
{
    const auto config = KSharedConfig::openConfig(u"orlarc"_s, KConfig::NoGlobals);
    Sound sound(config);
    const auto loud = [] { return SimulatedServices::volumes(SimulatedServices::find(u"sinks"_s, speakers)); };
    QTRY_COMPARE(sound.output().id, speakers);
    // Not before the person wants it.
    QCOMPARE(sound.volumeLimit(), 100);
    sound.setVolume(130);
    QTRY_COMPARE(loud(), (QList{100, 100}));
    sound.setAmplified(true);
    QCOMPARE(sound.volumeLimit(), 150);
    sound.setBalance(-50);
    sound.setVolume(130);
    QTRY_COMPARE(loud(), (QList{130, 65}));
    sound.setVolume(400);
    QTRY_COMPARE(loud(), (QList{150, 75}));
    // And back to the usual as soon as it is off, also while the output is silent, which goes on.
    sound.setMuted(true);
    sound.setAmplified(false);
    QCOMPARE(sound.volume(), 100);
    QTRY_COMPARE(loud(), (QList{100, 50}));
    QVERIFY(sound.isMuted());
    // What was below stays there.
    sound.setAmplified(true);
    sound.setVolume(70);
    sound.setBalance(0);
    sound.setAmplified(false);
    QTRY_COMPARE(loud(), (QList{70, 70}));
}

void SoundTest::changesPrograms()
{
    // Two streams of one program are one line, with the volume of the louder one.
    const auto first = program(u"Tocador"_s);
    const auto second = program(u"Tocador"_s);
    const auto streams = [] {
        return QJsonDocument::fromJson(SimulatedServices::pactl({u"-f"_s, u"json"_s, u"list"_s, u"sink-inputs"_s}))
            .array();
    };
    QTRY_COMPARE(streams().size(), 2);
    const QString last = QString::number(streams().last()["index"_L1].toInt());
    SimulatedServices::pactl({u"set-sink-input-volume"_s, last, u"120%"_s});
    QTRY_VERIFY(m_sound->state().programs.size() == 1 && m_sound->state().programs.first().volume == 120);
    QCOMPARE(m_sound->state().programs.first().name, u"Tocador"_s);
    QCOMPARE(m_sound->state().programs.first().icon, u"firefox"_s);
    const QString id = m_sound->state().programs.first().id;
    m_sound->setVolume(Target::Program, id, 33);
    QCOMPARE(m_sound->state().programs.first().volume, 33);
    QTRY_VERIFY(std::ranges::all_of(
        streams(), [](const QJsonValue &one) { return SimulatedServices::volumes(one.toObject()) == QList{33, 33}; }));
    m_sound->setMuted(Target::Program, id, true);
    QTRY_VERIFY(SimulatedServices::find(u"sink-inputs"_s, {})["mute"_L1].toBool());
    first->kill();
    second->kill();
    first->waitForFinished();
    second->waitForFinished();
    QTRY_COMPARE(m_sound->state().programs.size(), 0);
}

void SoundTest::programsHaveTheNameOfTheirApplication()
{
    Sound sound(KSharedConfig::openConfig(u"orlarc"_s, KConfig::NoGlobals));
    const auto process = program(u"Tocador"_s);
    QTRY_COMPARE(sound.programList().size(), 1);
    QCOMPARE(sound.programList().first().name, u"Tocador"_s);
    QCOMPARE(sound.programList().first().process.program, u"pacat"_s);
    const auto known = [](const QString &name) {
        return [name](const Process &one) {
            return one.program == name ? KnownProgram{.application = u"org.orla.Player.desktop"_s,
                                                      .name = u"Mídia"_s,
                                                      .icon = u"player"_s,
                                                      .ownIcon = true}
                                       : KnownProgram();
        };
    };
    // By its file, by the name that it gives itself, or not at all.
    for (const auto &[name, shown] : {std::pair(u"pacat"_s, u"Mídia"_s), std::pair(u"other"_s, u"Tocador"_s),
                                      std::pair(u"Tocador"_s, u"Mídia"_s)}) {
        sound.setRecognize(known(name));
        QCOMPARE(sound.programList().first().name, shown);
        QCOMPARE(sound.programList().first().ownIcon, shown == u"Mídia"_s);
    }
    // It is still the same one for the server.
    sound.setProgramVolume(sound.programList().first().id, 40);
    QTRY_COMPARE(SimulatedServices::volumes(SimulatedServices::find(u"sink-inputs"_s, {})), (QList{40, 40}));
    process->kill();
    process->waitForFinished();
    QTRY_COMPARE(sound.programList().size(), 0);
}

void SoundTest::keepsTheBalance()
{
    m_sound->setBalance(speakers, -40);
    QCOMPARE(output().balance, -40);
    QTRY_COMPARE(SimulatedServices::volumes(SimulatedServices::find(u"sinks"_s, speakers)), (QList{60, 36}));
    m_sound->setVolume(Target::Output, speakers, 30);
    QTRY_COMPARE(SimulatedServices::volumes(SimulatedServices::find(u"sinks"_s, speakers)), (QList{30, 18}));
    // Silence has no sides, and the person did not change them.
    m_sound->setVolume(Target::Output, speakers, 0);
    QTRY_COMPARE(SimulatedServices::volumes(SimulatedServices::find(u"sinks"_s, speakers)), (QList{0, 0}));
    QTest::qWait(100);
    QCOMPARE(output().balance, -40);
    m_sound->setVolume(Target::Output, speakers, 50);
    QTRY_COMPARE(SimulatedServices::volumes(SimulatedServices::find(u"sinks"_s, speakers)), (QList{50, 30}));
    // Both at once, before any answer of the server.
    m_sound->setBalance(speakers, 0);
    m_sound->setVolume(Target::Output, speakers, 70);
    m_sound->setBalance(speakers, 100);
    m_sound->setVolume(Target::Output, speakers, 40);
    QTRY_COMPARE(SimulatedServices::volumes(SimulatedServices::find(u"sinks"_s, speakers)), (QList{0, 40}));
    QCOMPARE(output().balance, 100);
}

void SoundTest::manyChanges()
{
    // As when a slider is dragged: what is shown never goes back to an older value.
    QList<int> shown;
    connect(m_sound.get(), &SoundServer::changed, this, [this, &shown] { shown.append(output().volume); });
    for (int percent = 60; percent <= 99; ++percent) {
        m_sound->setVolume(Target::Output, speakers, percent);
        QTest::qWait(4);
    }
    QTRY_COMPARE(SimulatedServices::volumes(SimulatedServices::find(u"sinks"_s, speakers)), (QList{99, 99}));
    QTest::qWait(200);
    QVERIFY2(std::ranges::is_sorted(shown), QDebug::toString(shown).toUtf8());
    QCOMPARE(output().volume, 99);
}

void SoundTest::devicesComeAndGo()
{
    m_services->obey("add-output orla.headset Fone de teste");
    QTRY_COMPARE(m_sound->state().outputs.size(), 3);
    QCOMPARE(output(u"orla.headset"_s).name, u"Fone de teste"_s);
    QCOMPARE(output(u"orla.headset"_s).kind, u"usb"_s);
    m_sound->use(Target::Output, u"orla.headset"_s);
    QTRY_VERIFY(output(u"orla.headset"_s).inUse);
    m_services->obey("remove-output orla.headset");
    QTRY_COMPARE(m_sound->state().outputs.size(), 2);
    // The server chose another one.
    QTRY_VERIFY(output().inUse || output(monitor).inUse);
}

// Whoever listens only for themselves does not want everybody to hear it. Somebody who chooses another output does.
// The server has an output of its own then, that nobody hears.
void SoundTest::computerWithoutAnyDevice()
{
    SimulatedServices::pactl({u"load-module"_s, u"module-null-sink"_s, u"sink_name=auto_null"_s});
    const auto remove = qScopeGuard([] {
        SimulatedServices::pactl({u"set-default-sink"_s, speakers});
        const QString modules = SimulatedServices::pactl({u"list"_s, u"short"_s, u"modules"_s});
        for (const QString &line : modules.split(u'\n')) {
            if (line.contains("auto_null"_L1)) {
                SimulatedServices::pactl({u"unload-module"_s, line.section(u'\t', 0, 0)});
            }
        }
    });
    SimulatedServices::pactl({u"set-default-sink"_s, u"auto_null"_s});
    const auto inUse = [this] { return std::ranges::any_of(m_sound->state().outputs, &SoundDevice::inUse); };
    QTRY_VERIFY(!inUse());
    QVERIFY(std::ranges::none_of(m_sound->state().outputs,
                                 [](const SoundDevice &one) { return one.id == "auto_null"_L1; }));
}

void SoundTest::phonesThatLeave()
{
    Sound sound(KSharedConfig::openConfig(u"orlarc"_s, KConfig::NoGlobals));
    const QSignalSpy lost(&sound, &Sound::outputLost);
    QTRY_VERIFY(sound.isAvailable());
    const auto connectPhones = [this, &sound] {
        m_services->obey("add-output orla.headset Fone de teste");
        QTRY_COMPARE(sound.outputList().size(), 3);
        sound.useOutput(u"orla.headset"_s);
        QTRY_COMPARE(sound.output().id, u"orla.headset"_s);
    };
    const auto takePhones = [this, &sound] {
        m_services->obey("remove-output orla.headset");
        QTRY_COMPARE(sound.outputList().size(), 2);
        QTRY_VERIFY(!sound.output().id.isEmpty());
        QTest::qWait(200);
    };
    // Also when they were in use for longer than the time that a farewell takes.
    connectPhones();
    QTest::qWait(2500);
    takePhones();
    QCOMPARE(lost.count(), 1);

    connectPhones();
    sound.useOutput(speakers);
    QTRY_COMPARE(sound.output().id, speakers);
    QTest::qWait(2100);
    takePhones();
    QCOMPARE(lost.count(), 1);

    // One that nobody listens to.
    m_services->obey("add-output orla.headset Fone de teste");
    QTRY_COMPARE(sound.outputList().size(), 3);
    sound.useOutput(speakers);
    QTRY_COMPARE(sound.output().id, speakers);
    QTest::qWait(2100);
    takePhones();
    QCOMPARE(lost.count(), 1);
}

void SoundTest::serverComesBack()
{
    QSignalSpy changes(m_sound.get(), &SoundServer::changed);
    m_services->obey("stop-sound");
    QTRY_VERIFY(!m_sound->state().available);
    QCOMPARE(m_sound->state(), SoundState{});
    // Nothing to change, and nothing to wait for.
    m_sound->setVolume(Target::Output, speakers, 5);
    m_sound->play(soundEffect(u"volume"_s, u"water"_s), 80);
    m_sound->setMetering(true);
    m_services->obey("start-sound");
    QTRY_VERIFY_WITH_TIMEOUT(m_sound->state().available && m_sound->state().outputs.size() == 2, 10'000);
    m_sound->setVolume(Target::Output, speakers, 45);
    QTRY_COMPARE(SimulatedServices::volumes(SimulatedServices::find(u"sinks"_s, speakers)), (QList{45, 45}));
}

void SoundTest::serverThatDoesNotAnswer()
{
    m_services->obey("pause-sound");
    QElapsedTimer elapsed;
    elapsed.start();
    for (int percent = 10; percent < 60; ++percent) {
        m_sound->setVolume(Target::Output, speakers, percent);
        m_sound->setMuted(Target::Input, microphone, percent % 2 == 0);
        m_sound->use(Target::Output, speakers);
        m_sound->play(soundEffect(u"volume"_s, u"water"_s), 10);
    }
    QCOMPARE_LT(elapsed.elapsed(), 100);
    QTRY_VERIFY_WITH_TIMEOUT(!m_sound->state().available, 7000);
    m_services->obey("resume-sound");
    QTRY_VERIFY_WITH_TIMEOUT(m_sound->state().available, 10'000);
    m_sound->setMuted(Target::Input, microphone, false);
}

void SoundTest::meter()
{
    QList<double> levels;
    connect(m_sound.get(), &SoundServer::levelChanged, this, [&levels](double level) { levels.append(level); });
    const QByteArray noise(576'000, '\x20'); // Three seconds.
    QTemporaryFile file;
    QVERIFY(file.open());
    file.write(noise);
    file.flush();
    // The server remembers the volume of each program, also the one that another test left silent.
    const auto playing = program(u"Ruído"_s, file.fileName());
    QTest::qWait(300);
    QVERIFY(levels.isEmpty());
    m_sound->setMetering(true);
    QTRY_VERIFY(!levels.isEmpty() && levels.last() > 0.01);
    QCOMPARE_LE(std::ranges::max(levels), 1.0);
    m_sound->setMetering(false);
    QCOMPARE(levels.last(), 0.0);
    QTest::qWait(200);
    levels.clear();
    QTest::qWait(200);
    QVERIFY(levels.isEmpty());
    QTRY_VERIFY(SimulatedServices::pactl({u"list"_s, u"short"_s, u"source-outputs"_s}).isEmpty());
    playing->kill();
    playing->waitForFinished();
}

void SoundTest::plays()
{
    QList<double> levels;
    connect(m_sound.get(), &SoundServer::levelChanged, this, [&levels](double level) { levels.append(level); });
    m_sound->setMetering(true);
    QTRY_VERIFY(!SimulatedServices::pactl({u"list"_s, u"short"_s, u"source-outputs"_s}).isEmpty());
    QTest::qWait(300);
    levels.clear();
    m_sound->play(soundEffect(u"notice"_s, u"water"_s), 100);
    QTRY_VERIFY(!levels.isEmpty() && std::ranges::max(levels) > 0.005);
    // It is not a program of the person, and it leaves nothing behind.
    QVERIFY(m_sound->state().programs.isEmpty());
    QTRY_VERIFY(SimulatedServices::pactl({u"list"_s, u"short"_s, u"sink-inputs"_s}).isEmpty());
}

void SoundTest::playsWhatThePersonWants()
{
    Sound sound(KSharedConfig::openConfig(u"orlarc"_s, KConfig::NoGlobals));
    QTRY_COMPARE(sound.output().id, speakers);
    QTRY_VERIFY(SimulatedServices::pactl({u"list"_s, u"short"_s, u"sink-inputs"_s}).isEmpty());
    const auto isHeard = [](const std::function<void()> &act) {
        const auto playing = [] {
            return !SimulatedServices::pactl({u"list"_s, u"short"_s, u"sink-inputs"_s}).isEmpty();
        };
        act();
        const bool heard = QTest::qWaitFor(playing, 400);
        // The next one begins in silence.
        return QTest::qWaitFor([&playing] { return !playing(); }, 4000) && heard;
    };
    QVERIFY(isHeard([&sound] { sound.play(u"notice"_s); }));
    sound.setSilenced({u"notice"_s, u"link"_s, u"unknown"_s}, true);
    QCOMPARE(sound.silenced(), (QStringList{u"link"_s, u"notice"_s}));
    QVERIFY(!isHeard([&sound] { sound.play(u"notice"_s); }));
    QVERIFY(isHeard([&sound] { sound.play(u"enter"_s); }));
    // To hear how it is, also while it is off, alone or with all the others.
    QVERIFY(isHeard([&sound] { sound.listen({u"notice"_s}); }));
    sound.setEffects(false);
    QVERIFY(!isHeard([&sound] { sound.play(u"enter"_s); }));
    QVERIFY(isHeard([&sound] { sound.listen({u"link"_s, u"unlink"_s}); }));
    sound.setMuted(true);
    QVERIFY(!isHeard([&sound] { sound.listen({u"notice"_s}); }));
    sound.setMuted(false);
    sound.setEffects(true);
    sound.setSilenced({u"notice"_s, u"link"_s}, false);
    QVERIFY(sound.silenced().isEmpty());
    QVERIFY(isHeard([&sound] { sound.play(u"notice"_s); }));
}

QTEST_GUILESS_MAIN(SoundTest)
#include "tst_sound.moc"
