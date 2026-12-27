#pragma once

#include <cstdint>

namespace Orla
{
// How the shell ends, for orla-session, and how orla-start ends, for the login. Any other number, or a signal, is a
// failure.
enum ExitCode : std::uint8_t {
    PersonLeft = 0,
    // This compositor cannot show the shell, so opening it again would not help.
    CompositorRefused = 4,
    // A part of the session is not installed.
    PartsMissing = 5,
    // This is not the place for another session.
    SessionRefused = 6,
    // The person asked for the normal mode again.
    OpenAgain = 10,
};
} // namespace Orla
