#pragma once

#include <QList>
#include <QStringList>
#include <QUrl>

#include <cstdint>
#include <expected>

class KService;

namespace Orla
{
enum class LaunchProblem : std::uint8_t {
    Unknown,        // There is no such application.
    NoCommand,      // Its desktop entry has no Exec.
    InvalidCommand, // Exec is malformed, or needs a shell to be understood.
    MissingProgram, // The program is not installed.
    NoTerminal,     // It runs in a terminal, and there is none.
    NotStarted,     // The system did not start it.
};

// The program and the arguments of a desktop entry, never through a shell. "terminal" is the command that runs another
// one in a terminal, for the entries that ask for it. The files go where the entry has a place for them.
[[nodiscard]] std::expected<QStringList, LaunchProblem>
launchCommand(const KService &service, const QStringList &terminal, const QList<QUrl> &files = {});
} // namespace Orla
