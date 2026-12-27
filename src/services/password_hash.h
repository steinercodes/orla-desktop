#pragma once

#include <QString>

namespace Orla
{
// What the system stores instead of a password, made with its own library in the way that it prefers. Empty when it was
// not possible.
[[nodiscard]] QString hashOfPassword(const QString &password);
} // namespace Orla
