#pragma once

#include "app_identity.h"

namespace orla::proof {

// Installed applications as reported by KService.
[[nodiscard]] QList<DesktopEntry> installedEntries();

} // namespace orla::proof
