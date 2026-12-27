#pragma once

#include <polkitqt1-identity.h>

namespace Orla
{
// How polkit names an account. The one that PolkitQt creates by itself is never released.
PolkitQt1::Identity accountIdentity(uid_t account);
} // namespace Orla
