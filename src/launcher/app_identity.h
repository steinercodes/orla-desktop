#pragma once

#include "application.h"

namespace Orla
{
// The application that a window belongs to, by the app_id it tells the compositor. Titles are never used. Returns null
// when nothing matches, or when the match would be ambiguous.
[[nodiscard]] const Application *applicationOfWindow(const Applications &applications, const QString &appId);

// The one that another program tells by its desktop entry, or by a name: the one of the application, or of its file.
[[nodiscard]] const Application *applicationNamed(const Applications &applications, const QString &entry,
                                                  const QString &name);
} // namespace Orla
