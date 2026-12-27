#include "password_hash.h"

#include <crypt.h>

#include <cstdlib>
#include <memory>

namespace Orla
{
namespace
{
struct Release {
    void operator()(void *memory) const
    {
        std::free(memory); // The library allocates it. NOLINT(cppcoreguidelines-no-malloc)
    }
};
} // namespace

QString hashOfPassword(const QString &password)
{
    // Without a method, a cost or a salt: the best that the library knows, and a salt of the kernel.
    const std::unique_ptr<char, Release> setting(crypt_gensalt_ra(nullptr, 0, nullptr, 0));
    if (!setting || password.isEmpty()) {
        return {};
    }
    QByteArray text = password.toUtf8();
    void *memory = nullptr;
    int size = 0;
    const char *result = crypt_ra(text.constData(), setting.get(), &memory, &size);
    const std::unique_ptr<void, Release> room(memory);
    text.fill('\0');
    // A failure can also be a text that is not a hash, and starts with an asterisk.
    return result == nullptr || *result == '*' ? QString() : QString::fromLatin1(result);
}
} // namespace Orla
