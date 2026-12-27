// Test password module for spec 0010. Installed on a real system it would be a back door, so it is never installed
// and only answers inside the laboratory, for the test account.

#include "lab_script.h"

#include <security/pam_appl.h>
#include <security/pam_ext.h>
#include <security/pam_modules.h>

#include <chrono>
#include <cstdlib>
#include <fstream>
#include <map>
#include <optional>
#include <span>
#include <sstream>
#include <string>
#include <string_view>
#include <sys/stat.h>
#include <thread>

using namespace orla::lab;

namespace {

constexpr auto marker = "/run/orla-lock-lab";
constexpr auto attemptsFile = "/run/orla-lab/attempts";
constexpr std::string_view testAccount = "visitante";
constexpr std::string_view scriptArgument = "script=";

const std::map<std::string, int, std::less<>> results{
    {"success", PAM_SUCCESS},
    {"wrong", PAM_AUTH_ERR},
    {"too-many", PAM_MAXTRIES},
    {"unavailable", PAM_AUTHINFO_UNAVAIL},
    {"denied", PAM_PERM_DENIED},
};

bool isInsideLaboratory(pam_handle_t *handle)
{
    struct stat status{};
    const char *user = nullptr;
    return stat(marker, &status) == 0 && pam_get_user(handle, &user, nullptr) == PAM_SUCCESS && user
        && user == testAccount;
}

std::optional<std::vector<Step>> loadScript(std::span<const char *> arguments)
{
    for (const std::string_view argument : arguments) {
        if (argument.starts_with(scriptArgument)) {
            const std::ifstream file{std::string(argument.substr(scriptArgument.size()))};
            std::ostringstream text;
            text << file.rdbuf();
            if (auto steps = parseScript(text.str()); file && steps) {
                return *std::move(steps);
            }
        }
    }
    return std::nullopt;
}

// Never writes what was answered, only whether it was right.
void record(std::string_view line)
{
    std::ofstream(attemptsFile, std::ios::app) << line << '\n';
}

int ask(pam_handle_t *handle, const Step &step, bool &matches)
{
    char *answer = nullptr;
    const int style = step.kind == StepKind::AskSecret ? PAM_PROMPT_ECHO_OFF : PAM_PROMPT_ECHO_ON;
    const int status = pam_prompt(handle, style, &answer, "%s", step.text.c_str());
    if (status == PAM_SUCCESS) {
        const bool right = answer && step.expected == answer;
        matches = matches && right;
        record(right ? "right" : "wrong");
    }
    std::free(answer);
    return status;
}

int runScript(pam_handle_t *handle, const std::vector<Step> &steps)
{
    bool matches = true;
    for (const Step &step : steps) {
        int status = PAM_SUCCESS;
        switch (step.kind) {
        case StepKind::AskSecret:
        case StepKind::AskVisible:
            status = ask(handle, step, matches);
            break;
        case StepKind::Info:
            status = pam_info(handle, "%s", step.text.c_str());
            break;
        case StepKind::Error:
            status = pam_error(handle, "%s", step.text.c_str());
            break;
        case StepKind::SleepMilliseconds:
            std::this_thread::sleep_for(std::chrono::milliseconds(std::stoul(step.text)));
            break;
        case StepKind::FailDelayMicroseconds:
            status = pam_fail_delay(handle, static_cast<unsigned>(std::stoul(step.text)));
            break;
        case StepKind::Return:
            const auto result = results.find(step.text);
            return result == results.end() ? PAM_SERVICE_ERR : result->second;
        }
        if (status != PAM_SUCCESS) {
            return status;
        }
    }
    return matches && !steps.empty() ? PAM_SUCCESS : PAM_AUTH_ERR;
}

} // namespace

extern "C" {

[[gnu::visibility("default")]] int pam_sm_authenticate(pam_handle_t *handle, int, int count, const char **arguments)
{
    if (!isInsideLaboratory(handle)) {
        return PAM_PERM_DENIED;
    }
    const auto steps = loadScript(std::span(arguments, static_cast<std::size_t>(count)));
    return steps ? runScript(handle, *steps) : PAM_SERVICE_ERR;
}

[[gnu::visibility("default")]] int pam_sm_setcred(pam_handle_t *, int, int, const char **)
{
    return PAM_IGNORE;
}

} // extern "C"
