#include "lab_script.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <optional>
#include <ranges>
#include <utility>

namespace orla::lab {

namespace {

constexpr std::array<std::pair<std::string_view, StepKind>, 7> stepNames{{
    {"ask-secret", StepKind::AskSecret},
    {"ask-visible", StepKind::AskVisible},
    {"info", StepKind::Info},
    {"error", StepKind::Error},
    {"sleep-ms", StepKind::SleepMilliseconds},
    {"fail-delay-us", StepKind::FailDelayMicroseconds},
    {"return", StepKind::Return},
}};

bool isQuestion(StepKind kind)
{
    return kind == StepKind::AskSecret || kind == StepKind::AskVisible;
}

bool isNumber(std::string_view text)
{
    unsigned value = 0;
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
    return error == std::errc() && end == text.data() + text.size();
}

std::optional<Step> parseStep(std::string_view line)
{
    std::vector<std::string> fields;
    for (const auto field : std::views::split(line, '\t')) {
        fields.emplace_back(std::string_view(field));
    }
    const auto name = std::ranges::find(stepNames, std::string_view(fields.front()), &decltype(stepNames)::value_type::first);
    if (name == stepNames.end() || fields.size() != (isQuestion(name->second) ? 3U : 2U)) {
        return std::nullopt;
    }
    const StepKind kind = name->second;
    if ((kind == StepKind::SleepMilliseconds || kind == StepKind::FailDelayMicroseconds) && !isNumber(fields[1])) {
        return std::nullopt;
    }
    return Step{kind, fields[1], isQuestion(kind) ? fields[2] : std::string()};
}

} // namespace

std::expected<std::vector<Step>, std::string> parseScript(std::string_view text)
{
    std::vector<Step> steps;
    int number = 0;
    for (const auto part : std::views::split(text, '\n')) {
        ++number;
        const std::string_view line(part);
        if (line.empty() || line.starts_with('#')) {
            continue;
        }
        auto step = parseStep(line);
        if (!step) {
            return std::unexpected("invalid step in line " + std::to_string(number));
        }
        steps.push_back(std::move(*step));
    }
    return steps;
}

} // namespace orla::lab
