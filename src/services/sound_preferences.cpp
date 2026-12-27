#include "sound_preferences.h"

#include "sound_effects.h"

#include <algorithm>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
constexpr Range percentRange{0, 100};

const QStringList &timbres()
{
    static const QStringList names{u"water"_s, u"wood"_s, u"crystal"_s};
    return names;
}

std::optional<SoundPreferences::Gains> parseGains(const QString &text)
{
    const QStringList parts = text.split(u',');
    if (parts.size() != static_cast<qsizetype>(SoundPreferences::bandCount)) {
        return std::nullopt;
    }
    SoundPreferences::Gains gains{};
    for (std::size_t i = 0; i < gains.size(); ++i) {
        const std::optional<int> gain =
            parseInt(parts.at(static_cast<qsizetype>(i)).trimmed(), SoundPreferences::gainRange);
        if (!gain) {
            return std::nullopt;
        }
        gains[i] = *gain;
    }
    return gains;
}

// Only the sounds that there are, each of them once.
QStringList knownEffects(const QStringList &names)
{
    QStringList known = soundEffects();
    known.removeIf([&names](const QString &effect) { return !names.contains(effect); });
    return known;
}
} // namespace

SoundPreferences SoundPreferences::read(const KConfigGroup &group)
{
    const auto text = [&group](const char *key) { return group.readEntry(key, QString()); };
    const SoundPreferences defaults;
    return {.equalizer = parseGains(text("Equalizer")).value_or(defaults.equalizer),
            .mono = parseBool(text("Mono")).value_or(defaults.mono),
            .effects = parseBool(text("Effects")).value_or(defaults.effects),
            .timbre = parseChoice(text("Timbre"), timbres()).value_or(defaults.timbre),
            .effectsVolume = parseInt(text("EffectsVolume"), percentRange).value_or(defaults.effectsVolume),
            .silenced = knownEffects(text("Silenced").split(u',')),
            .amplified = parseBool(text("Amplified")).value_or(defaults.amplified)};
}

Entries SoundPreferences::entries() const
{
    QStringList gains;
    std::ranges::transform(equalizer, std::back_inserter(gains), [](int gain) { return QString::number(gain); });
    return {
        {u"Equalizer"_s, gains.join(u',')},
        {u"Mono"_s, boolText(mono)},
        {u"Effects"_s, boolText(effects)},
        {u"Timbre"_s, timbre},
        {u"EffectsVolume"_s, QString::number(effectsVolume)},
        {u"Silenced"_s, silenced.join(u',')},
        {u"Amplified"_s, boolText(amplified)},
    };
}

bool SoundPreferences::isValid() const
{
    return std::ranges::all_of(equalizer, [](int gain) { return gainRange.contains(gain); }) &&
           timbres().contains(timbre) && percentRange.contains(effectsVolume) && silenced == knownEffects(silenced);
}
} // namespace Orla
