#pragma once

#include <QString>

#include <functional>
#include <optional>

namespace Orla
{
// When something began, in a way that still tells how long ago it was after the computer slept, after its clock was set
// and after it started again.
struct Moment {
    QString start{};     // Of which start of the computer the next one counts.
    qint64 running = 0;  // Milliseconds since then, also of those while it slept.
    qint64 calendar = 0; // Milliseconds since 1970, by the clock of the system. All that is left after another start.

    bool operator==(const Moment &) const = default;

    [[nodiscard]] static Moment now();
    // In milliseconds, never below zero.
    [[nodiscard]] qint64 until(const Moment &later) const;

    [[nodiscard]] QString text() const;
    [[nodiscard]] static std::optional<Moment> parse(const QString &text);
};

// The tests have clocks of their own.
using MomentSource = std::function<Moment()>;
} // namespace Orla
