#pragma once

#include <QByteArray>
#include <QStringList>

namespace Orla
{
// Those of these Wayland interfaces that the compositor of the program does not offer.
[[nodiscard]] QStringList missingInterfaces(const QList<QByteArray> &wanted);
} // namespace Orla
