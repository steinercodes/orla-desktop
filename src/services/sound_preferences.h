#pragma once

#include "stored_values.h"

#include <array>

namespace Orla
{
// What Orla itself keeps about the sound. The volume, the balance and the devices belong to the sound server.
struct SoundPreferences {
    static constexpr std::size_t bandCount = 5;
    static constexpr Range gainRange{-12, 12}; // Decibels.
    using Gains = std::array<int, bandCount>;

    Gains equalizer{};
    bool mono = false;
    bool effects = true;                      // The short sounds of the desktop.
    QString timbre = QStringLiteral("water"); // Or "wood" or "crystal".
    int effectsVolume = 80;
    QStringList silenced;   // Of soundEffects(), in that order: those that the person does not want to hear.
    bool amplified = false; // The volume of the output can go above 100%.

    [[nodiscard]] bool isFlat() const
    {
        return equalizer == Gains{};
    }
    bool operator==(const SoundPreferences &) const = default;

    // Every value that is missing or not valid becomes the default one, on its own.
    [[nodiscard]] static SoundPreferences read(const KConfigGroup &group);
    [[nodiscard]] Entries entries() const;
    [[nodiscard]] bool isValid() const;
};
} // namespace Orla
