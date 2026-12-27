#pragma once

#include "desktop.h"

#include <span>

namespace Orla
{
// One of the six styles of the design: dados/estilos.json.
struct Style {
    QString id; // Also a stable key of the preferences.
    Arrangement arrangement;
    int windowRadius;
};

[[nodiscard]] std::span<const Style> styles();
[[nodiscard]] const Style *findStyle(const QString &id);
} // namespace Orla
