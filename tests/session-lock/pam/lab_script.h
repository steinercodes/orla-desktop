#pragma once

#include <expected>
#include <string>
#include <string_view>
#include <vector>

namespace orla::lab {

enum class StepKind { AskSecret, AskVisible, Info, Error, SleepMilliseconds, FailDelayMicroseconds, Return };

struct Step {
    StepKind kind;
    std::string text; // The message, number or result name.
    std::string expected; // Only for questions.

    bool operator==(const Step &) const = default;
};

// One step per line, with fields separated by tabs. Empty lines and lines starting with # are ignored.
// The error tells which line is wrong, without repeating it, because it can hold an expected answer.
std::expected<std::vector<Step>, std::string> parseScript(std::string_view text);

} // namespace orla::lab
