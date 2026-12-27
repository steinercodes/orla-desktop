#include "sound.h"

#include "appearance_settings.h"
#include "sound_effects.h"

#include <QLoggingCategory>
#include <QQmlEngine>

#include <algorithm>

using namespace Qt::StringLiterals;

Q_DECLARE_LOGGING_CATEGORY(lcSound)

namespace Orla
{
namespace
{
// A key that is held down repeats faster than its sound ends.
constexpr int shortestPause = 70; // Milliseconds.
// The server chooses another output before or after it tells that the one in use went away.
constexpr int longestFarewell = 2000;

bool isPortable(const SoundDevice &device)
{
    return device.kind == "headphones"_L1 || device.kind == "bluetooth"_L1 || device.kind == "usb"_L1;
}
} // namespace

Sound::Sound(const KSharedConfig::Ptr &config, QObject *parent)
    : QObject(parent), m_preferences(config, u"Sound"_s), m_watcher(KConfigWatcher::create(config))
{
    connect(&m_server, &SoundServer::changed, this, &Sound::take);
    connect(&m_server, &SoundServer::levelChanged, this, [this](double level) {
        m_level = level;
        Q_EMIT levelChanged();
    });
    connect(m_watcher.data(), &KConfigWatcher::configChanged, this, [this](const KConfigGroup &group) {
        if (group.name() == m_preferences.name() && m_preferences.reload()) {
            Q_EMIT preferencesChanged();
        }
    });
}

Sound *Sound::create(QQmlEngine *engine, QJSEngine *)
{
    return new Sound(AppearanceSettings::openConfig(), engine);
}

SoundDevice Sound::inUse(const QList<SoundDevice> &devices)
{
    const auto found = std::ranges::find(devices, true, &SoundDevice::inUse);
    return found == devices.end() ? SoundDevice{} : *found;
}

void Sound::take()
{
    const SoundState &state = m_server.state();
    m_outputs.setItems(state.outputs);
    m_inputs.setItems(state.inputs);
    m_programs.setItems(recognized(state.programs));
    Q_EMIT changed();
    watchOutput();
}

void Sound::setRecognize(Recognize recognize)
{
    m_recognize = std::move(recognize);
    take();
}

QList<SoundProgram> Sound::recognized(QList<SoundProgram> programs) const
{
    if (m_recognize) {
        for (SoundProgram &program : programs) {
            KnownProgram known = m_recognize(program.process);
            if (known.name.isEmpty()) {
                known = m_recognize({.entry = {}, .program = program.name});
            }
            if (!known.name.isEmpty()) {
                program.name = known.name;
                program.icon = known.icon;
                program.ownIcon = known.ownIcon;
            }
        }
    }
    return programs;
}

void Sound::watchOutput()
{
    const SoundState &state = m_server.state();
    if (!state.available) {
        m_portable = {};
        return;
    }
    if (!m_portable.id.isEmpty()) {
        const auto same = std::ranges::find(state.outputs, m_portable.id, &SoundDevice::id);
        // The same card has the phones and the speakers of many computers.
        const bool isLost = same == state.outputs.end()
                                ? !m_sincePortable.isValid() || !m_sincePortable.hasExpired(longestFarewell)
                                : same->inUse && !isPortable(*same);
        if (isLost) {
            m_portable = {};
            Q_EMIT outputLost();
        }
    }
    if (const SoundDevice now = output(); isPortable(now)) {
        m_portable = now;
        m_sincePortable.invalidate();
    } else if (!m_portable.id.isEmpty() && !m_sincePortable.isValid()) {
        m_sincePortable.start();
    }
}

void Sound::setVolume(int percent)
{
    const QString id = output().id;
    if (isMuted()) {
        m_server.setMuted(SoundServer::Target::Output, id, false);
    }
    m_server.setVolume(SoundServer::Target::Output, id, std::min(percent, volumeLimit()));
}

void Sound::setAmplified(bool amplified)
{
    change(&SoundPreferences::amplified, amplified);
    if (volume() > volumeLimit()) {
        m_server.setVolume(SoundServer::Target::Output, output().id, volumeLimit());
    }
}

void Sound::setMuted(bool muted)
{
    m_server.setMuted(SoundServer::Target::Output, output().id, muted);
}

void Sound::setBalance(int balance)
{
    m_server.setBalance(output().id, balance);
}

void Sound::setInputVolume(int percent)
{
    const QString id = input().id;
    if (isInputMuted()) {
        m_server.setMuted(SoundServer::Target::Input, id, false);
    }
    m_server.setVolume(SoundServer::Target::Input, id, percent);
}

void Sound::setInputMuted(bool muted)
{
    m_server.setMuted(SoundServer::Target::Input, input().id, muted);
}

void Sound::useOutput(const QString &id)
{
    m_server.use(SoundServer::Target::Output, id);
}

void Sound::useInput(const QString &id)
{
    m_server.use(SoundServer::Target::Input, id);
}

void Sound::setProgramVolume(const QString &program, int percent)
{
    m_server.setMuted(SoundServer::Target::Program, program, false);
    m_server.setVolume(SoundServer::Target::Program, program, percent);
}

void Sound::setMetering(bool metering)
{
    if (metering != m_metering) {
        m_metering = metering;
        m_server.setMetering(metering);
        Q_EMIT meteringChanged();
    }
}

QList<int> Sound::equalizer() const
{
    const SoundPreferences::Gains &gains = m_preferences.values().equalizer;
    return {gains.begin(), gains.end()};
}

void Sound::setEqualizer(const QList<int> &gains)
{
    SoundPreferences next = m_preferences.values();
    if (gains.size() != static_cast<qsizetype>(next.equalizer.size())) {
        qCWarning(lcSound) << "The equalizer has five bands";
        return;
    }
    std::ranges::copy(gains, next.equalizer.begin());
    save(next);
}

void Sound::save(const SoundPreferences &next)
{
    if (next == m_preferences.values()) {
        return;
    }
    const bool saved = m_preferences.save(next);
    if (m_preferences.reload()) {
        Q_EMIT preferencesChanged();
    }
    if (!saved) {
        qCWarning(lcSound) << "The preferences of the sound were not saved";
        Q_EMIT saveFailed();
    }
}

void Sound::play(const QString &effect)
{
    if (!hasEffects() || isMuted() || silenced().contains(effect) ||
        (effect == m_played && m_sincePlayed.isValid() && m_sincePlayed.elapsed() < shortestPause)) {
        return;
    }
    m_played = effect;
    m_sincePlayed.start();
    m_server.play(soundEffect(effect, timbre()), effectsVolume());
}

void Sound::listen(const QStringList &effects)
{
    if (isMuted()) {
        return;
    }
    QByteArray samples;
    for (const QString &effect : effects) {
        if (!samples.isEmpty()) {
            samples.append(soundPause());
        }
        samples.append(soundEffect(effect, timbre()));
    }
    m_server.play(samples, effectsVolume());
}

void Sound::setSilenced(const QStringList &effects, bool silenced)
{
    const QStringList before = this->silenced();
    QStringList next = soundEffects();
    next.removeIf(
        [&](const QString &effect) { return !(effects.contains(effect) ? silenced : before.contains(effect)); });
    change(&SoundPreferences::silenced, next);
}
} // namespace Orla
