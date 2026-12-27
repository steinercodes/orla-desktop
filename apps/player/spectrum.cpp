#include "spectrum.h"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <numeric>

namespace Orla
{
namespace
{
// The design counts in frames of a screen that has sixty of them in a second.
constexpr double frames = 60;
constexpr double phaseOfFrame = .016;
constexpr double stepOfFrame = .14;
constexpr double smoothing = .82;
// What the analyser of a browser calls nothing and everything, in decibels.
constexpr float lowest = -100;
constexpr float highest = -30;
// After this, all of the waves are where they began (waves.frag).
constexpr double wholePhase = 100 * std::numbers::pi;
constexpr std::array<std::array<int, 2>, 4> limits{{{1, 4}, {4, 12}, {12, 34}, {34, 80}}};

struct Tables {
    std::array<float, Spectrum::window> weight{}; // The window of Blackman.
    std::array<float, Spectrum::window> cosine{};
    std::array<float, Spectrum::window> sine{};

    Tables()
    {
        for (std::size_t i = 0; i < Spectrum::window; ++i) {
            const double turn = 2 * std::numbers::pi * static_cast<double>(i) / Spectrum::window;
            weight[i] = static_cast<float>(.42 - .5 * std::cos(turn) + .08 * std::cos(2 * turn));
            cosine[i] = static_cast<float>(std::cos(turn));
            sine[i] = static_cast<float>(std::sin(turn));
        }
    }
};

// The part that a time of "seconds" does of what is left.
double partOf(double inFrame, double seconds)
{
    return 1 - std::pow(1 - inFrame, seconds * frames);
}
} // namespace

void Spectrum::hear(std::span<const float> sound)
{
    const std::span<const float> last = sound.last(std::min<std::size_t>(sound.size(), window));
    std::shift_left(m_sound.begin(), m_sound.end(), static_cast<std::ptrdiff_t>(last.size()));
    // A damaged file may have anything in it, and one value that is not a number would stay in the waves forever.
    std::ranges::transform(last, m_sound.end() - static_cast<std::ptrdiff_t>(last.size()),
                           [](float value) { return std::isfinite(value) ? std::clamp(value, -1.F, 1.F) : 0.F; });
}

void Spectrum::silence()
{
    m_sound.fill(0);
    m_smooth.fill(0);
}

std::array<float, 4> Spectrum::bands()
{
    static const Tables tables;
    std::array<float, bins> level{};
    for (std::size_t bin = 1; bin < bins; ++bin) {
        float real = 0;
        float imaginary = 0;
        for (std::size_t i = 0; i < window; ++i) {
            const float value = m_sound[i] * tables.weight[i];
            const std::size_t turn = i * bin % window;
            real += value * tables.cosine[turn];
            imaginary += value * tables.sine[turn];
        }
        const float now = std::hypot(real, imaginary) / window;
        m_smooth[bin] = static_cast<float>(smoothing) * m_smooth[bin] + static_cast<float>(1 - smoothing) * now;
        const float decibels = m_smooth[bin] > 0 ? 20 * std::log10(m_smooth[bin]) : lowest;
        level[bin] = std::clamp((decibels - lowest) / (highest - lowest), 0.F, 1.F);
    }
    std::array<float, 4> result{};
    std::ranges::transform(limits, result.begin(), [&level](const std::array<int, 2> &band) {
        const auto *const first = level.cbegin() + band[0];
        const auto *const last = level.cbegin() + band[1];
        return std::accumulate(first, last, 0.F) / static_cast<float>(band[1] - band[0]);
    });
    return result;
}

void Spectrum::advance(double seconds)
{
    // Somebody may have stopped the program for a while.
    const double time = std::clamp(seconds, 0., .25);
    const std::array<float, 4> now = bands();
    const auto part = static_cast<float>(partOf(stepOfFrame, time));
    m_strength += (QVector4D(now[0], now[1], now[2], now[3]) - m_strength) * part;
    m_phase = std::fmod(m_phase + phaseOfFrame * frames * time, wholePhase);
    Q_EMIT moved();
}
} // namespace Orla
