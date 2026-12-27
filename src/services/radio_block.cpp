#include "radio_block.h"

#include <QFile>

#include <linux/rfkill.h>

namespace Orla
{
bool unblockBluetooth(const QString &device)
{
    QFile file(device);
    // Never create it: without the device there is nothing to unblock.
    if (!file.open(QIODevice::WriteOnly | QIODevice::ExistingOnly | QIODevice::Unbuffered)) {
        return false;
    }
    rfkill_event event{};
    event.type = RFKILL_TYPE_BLUETOOTH;
    event.op = RFKILL_OP_CHANGE_ALL;
    event.soft = 0;
    return file.write(reinterpret_cast<const char *>(&event), RFKILL_EVENT_SIZE_V1) == RFKILL_EVENT_SIZE_V1;
}
} // namespace Orla
