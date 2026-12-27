#include "sound_effects.h"

#include <QMap>

#include <algorithm>
#include <cmath>
#include <numbers>
#include <vector>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
constexpr double samplesEachSecond = 48'000;
constexpr double attack = 0.008;   // Seconds until the loudest moment.
constexpr double silence = 0.0001; // What the sound fades to.
constexpr double breath = 0.02;    // Seconds after the last one, so that its end is not cut.
constexpr double pause = 0.25;     // Seconds between two sounds.
constexpr int alarmRings = 6;

enum class Wave : std::uint8_t { Sine, Triangle };

struct Tone {
    double pitch; // Hertz.
    double at;    // Seconds.
    double length;
    double gain;
    Wave wave = Wave::Sine;
    double endPitch = 0; // When it glides.
};

struct Timbre {
    double pitch;
    std::optional<Wave> wave;
    double length;
};

const QMap<QString, QList<Tone>> &effects()
{
    static const QMap<QString, QList<Tone>> all = [] {
        QList<Tone> alarm;
        for (int i = 0; i < alarmRings; ++i) {
            alarm.append({880, i * 0.42, 0.2, 0.2});
            alarm.append({1320, i * 0.42 + 0.12, 0.22, 0.15});
        }
        return QMap<QString, QList<Tone>>{
            {u"volume"_s, {{660, 0, 0.09, 0.13}}},
            {u"notice"_s, {{784, 0, 0.32, 0.13}, {1175, 0.1, 0.45, 0.1}}},
            {u"trash"_s, {{260, 0, 0.16, 0.13, Wave::Triangle, 90}, {180, 0.07, 0.14, 0.08, Wave::Triangle, 70}}},
            {u"link"_s, {{523, 0, 0.16, 0.11}, {784, 0.1, 0.26, 0.11}}},
            {u"unlink"_s, {{659, 0, 0.16, 0.1}, {440, 0.1, 0.26, 0.1}}},
            {u"alarm"_s, alarm},
            {u"open"_s, {{420, 0, 0.12, 0.07, Wave::Sine, 640}}},
            {u"enter"_s, {{440, 0, 0.3, 0.08}, {554, 0.07, 0.3, 0.08}, {659, 0.14, 0.42, 0.09}}},
            {u"refused"_s, {{196, 0, 0.13, 0.13, Wave::Triangle}, {165, 0.12, 0.2, 0.13, Wave::Triangle}}},
        };
    }();
    return all;
}

Timbre timbreOf(const QString &name)
{
    if (name == "wood"_L1) {
        return {0.5, Wave::Triangle, 0.5};
    }
    if (name == "crystal"_L1) {
        return {2, Wave::Sine, 1.7};
    }
    return {1, std::nullopt, 1};
}

// Of an oscillator, for a part of a turn from 0 to 1.
double valueOf(Wave wave, double turn)
{
    if (wave == Wave::Sine) {
        return std::sin(2 * std::numbers::pi * turn);
    }
    return turn < 0.25 ? 4 * turn : turn < 0.75 ? 2 - 4 * turn : 4 * turn - 4;
}

void add(std::vector<float> &samples, const Tone &tone)
{
    const auto first = static_cast<std::size_t>(tone.at * samplesEachSecond);
    const auto count = static_cast<std::size_t>(tone.length * samplesEachSecond);
    double turn = 0;
    for (std::size_t i = 0; i < count && first + i < samples.size(); ++i) {
        const double time = static_cast<double>(i) / samplesEachSecond;
        const double pitch =
            tone.endPitch > 0 ? tone.pitch * std::pow(tone.endPitch / tone.pitch, time / tone.length) : tone.pitch;
        const double loudness =
            time < attack ? tone.gain * time / attack
                          : tone.gain * std::pow(silence / tone.gain, (time - attack) / (tone.length - attack));
        samples[first + i] += static_cast<float>(valueOf(tone.wave, turn) * loudness);
        turn = std::fmod(turn + pitch / samplesEachSecond, 1);
    }
}
} // namespace

QStringList soundEffects()
{
    return effects().keys();
}

QByteArray soundPause()
{
    return {static_cast<qsizetype>(pause * samplesEachSecond) * static_cast<qsizetype>(sizeof(float)), '\0'};
}

QByteArray soundEffect(const QString &name, const QString &timbre)
{
    QList<Tone> tones = effects().value(name);
    if (tones.isEmpty()) {
        return {};
    }
    const Timbre changes = timbreOf(timbre);
    double end = 0;
    for (Tone &tone : tones) {
        tone.pitch *= changes.pitch;
        tone.endPitch *= changes.pitch;
        tone.length *= changes.length;
        tone.wave = changes.wave.value_or(tone.wave);
        end = std::max(end, tone.at + tone.length);
    }
    std::vector<float> samples(static_cast<std::size_t>((end + breath) * samplesEachSecond));
    for (const Tone &tone : std::as_const(tones)) {
        add(samples, tone);
    }
    return {reinterpret_cast<const char *>(samples.data()), static_cast<qsizetype>(samples.size() * sizeof(float))};
}
} // namespace Orla
