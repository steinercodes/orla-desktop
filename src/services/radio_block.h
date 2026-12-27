#pragma once

#include <QString>

namespace Orla
{
// Another desktop, or a key of the keyboard, may have turned the Bluetooth of the computer off below BlueZ, which
// cannot undo that. This does what they do, with the same device, to which the person at the computer has access.
[[nodiscard]] bool unblockBluetooth(const QString &device = QStringLiteral("/dev/rfkill"));
} // namespace Orla
