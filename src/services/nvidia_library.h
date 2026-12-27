#pragma once

#include "load_reader.h"

#include <QLibrary>

namespace Orla
{
// The driver of NVIDIA tells nothing in /sys. This is the library that it installs for that, NVML, with only its
// documented calls. Nothing of it is needed to build Orla, and without the driver every value is unknown.
class NvidiaLibrary
{
public:
    NvidiaLibrary();
    ~NvidiaLibrary();
    Q_DISABLE_COPY_MOVE(NvidiaLibrary)

    // Of the card at this address, such as "0000:01:00.0".
    [[nodiscard]] GraphicsValues read(const QString &address);

private:
    QLibrary m_library;
    bool m_ready = false;
};
} // namespace Orla
