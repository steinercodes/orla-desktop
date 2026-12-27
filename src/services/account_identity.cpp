// Before Qt, whose "signals" is a name in there.
#include <polkit/polkit.h>

#include "account_identity.h"

namespace Orla
{
PolkitQt1::Identity accountIdentity(uid_t account)
{
    PolkitIdentity *identity = polkit_unix_user_new(static_cast<gint>(account));
    PolkitQt1::Identity result(identity); // Has its own reference.
    g_object_unref(identity);
    return result;
}
} // namespace Orla
