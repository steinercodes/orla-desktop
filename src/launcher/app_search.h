#pragma once

#include "application.h"

namespace Orla
{
// Without accents or capital letters, as O.fold in design/orla-core.js.
[[nodiscard]] QString folded(const QString &text);

// The applications whose names or description contain the text, the ones whose name starts with it first. Within the
// same rank, and with an empty text, the order given is kept.
// By their names. Another desktop may have an application with the same name, and then the one of Orla comes first.
void sortApplications(Applications &applications);
[[nodiscard]] Applications searchApplications(const Applications &applications, const QString &text);
} // namespace Orla
