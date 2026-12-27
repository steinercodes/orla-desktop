// In the place of /usr/bin/passwd, with the same conversation: misc_conv of the library of PAM, without any PAM behind
// it. The password that it knows is in a file beside it, and its name tells how it behaves. It never touches an
// account.
#include <security/pam_appl.h>
#include <security/pam_misc.h>

#include <unistd.h>

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <optional>
#include <string>

namespace
{
std::optional<std::string> talk(int style, const char *text)
{
    const pam_message message{.msg_style = style, .msg = text};
    const pam_message *messages = &message;
    pam_response *answers = nullptr;
    if (misc_conv(1, &messages, &answers, nullptr) != PAM_SUCCESS || answers == nullptr) {
        return std::nullopt;
    }
    std::optional<std::string> result;
    if (answers->resp != nullptr) {
        result = answers->resp;
        std::free(answers->resp);
    }
    std::free(answers);
    return result;
}

int refuse()
{
    std::fputs("passwd: Authentication token manipulation error\npasswd: password unchanged\n", stderr);
    return 10;
}
} // namespace

int main(int argc, char **argv)
{
    const std::filesystem::path place = std::filesystem::read_symlink("/proc/self/exe").parent_path();
    const std::string behavior = std::filesystem::path(argv[0]).filename();
    {
        // For the test: what anybody could see of this program from outside.
        std::ofstream seen(place / "seen");
        for (int i = 1; i < argc; ++i) {
            seen << argv[i] << '\n';
        }
        for (char **entry = environ; *entry != nullptr; ++entry) {
            seen << *entry << '\n';
        }
    }
    if (behavior == "mute") {
        // Until nobody talks to it any more.
        char byte = 0;
        while (::read(STDIN_FILENO, &byte, 1) > 0) {
        }
        return 1;
    }
    if (behavior == "strange") {
        return talk(PAM_PROMPT_ECHO_ON, "Number of the token: ") ? 0 : refuse();
    }
    std::string known;
    std::getline(std::ifstream(place / "known"), known);
    const auto present = talk(PAM_PROMPT_ECHO_OFF, "Current password: ");
    if (!present || *present != known) {
        return refuse();
    }
    if (behavior == "soon") {
        talk(PAM_ERROR_MSG, "You must wait longer to change your password.");
        return refuse();
    }
    // As pam_unix: it asks up to three times.
    for (int i = 0; i < 3; ++i) {
        const auto next = talk(PAM_PROMPT_ECHO_OFF, "New password: ");
        if (!next) {
            return refuse();
        }
        if (behavior == "strict") {
            talk(PAM_ERROR_MSG,
                 "BAD PASSWORD: The password fails the dictionary check - it is based on a dictionary word");
            continue;
        }
        const auto again = talk(PAM_PROMPT_ECHO_OFF, "Retype new password: ");
        if (!again || *again != *next) {
            talk(PAM_ERROR_MSG, "Sorry, passwords do not match.");
            continue;
        }
        if (*next == known) {
            talk(PAM_ERROR_MSG, "Password has been already used. Choose another.");
            continue;
        }
        if (next->size() < 6) {
            talk(PAM_ERROR_MSG, "You must choose a longer password.");
            continue;
        }
        std::ofstream(place / "known") << *next << '\n';
        std::puts("passwd: password updated successfully");
        return 0;
    }
    return refuse();
}
