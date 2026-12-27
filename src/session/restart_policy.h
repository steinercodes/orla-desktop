#pragma once

#include <chrono>
#include <cstdint>

namespace Orla
{
// What to do when the shell fails. Most failures are isolated: it comes back at once. When they repeat, it comes back
// in the safe mode, and if that fails too, the person is asked, so as not to keep the computer busy.
class RestartPolicy
{
public:
    enum class Step : std::uint8_t {
        Open,
        OpenSafe,
        Ask,
    };

    static constexpr int failuresToSafe = 3;
    static constexpr int failuresToAsk = 6;
    // Until the next attempt when nobody answered.
    static constexpr std::chrono::milliseconds pause = std::chrono::seconds(30);
    // A shell that stayed open for this long was working, so the next failure is a new one.
    static constexpr std::chrono::milliseconds healthy = std::chrono::minutes(1);

    // "open" is how long the shell was open before it failed.
    [[nodiscard]] Step failed(std::chrono::milliseconds open);

private:
    int m_failures = 0;
};
} // namespace Orla
