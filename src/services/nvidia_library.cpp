#include "nvidia_library.h"

#include <algorithm>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
// From the reference of NVML. Every call returns 0 when it did what it should.
struct Device;
struct Utilization {
    unsigned int processor;
    unsigned int memory;
};
using Call = int (*)();
using FindDevice = int (*)(const char *, Device **);
using ReadUtilization = int (*)(Device *, Utilization *);
using ReadTemperature = int (*)(Device *, int sensor, unsigned int *);
constexpr int sensorOfTheProcessor = 0;
} // namespace

NvidiaLibrary::NvidiaLibrary() : m_library(u"nvidia-ml"_s, 1)
{
    const auto start = reinterpret_cast<Call>(m_library.resolve("nvmlInit_v2"));
    // It also fails after an update of the driver, until the computer starts again.
    m_ready = start != nullptr && start() == 0;
}

NvidiaLibrary::~NvidiaLibrary()
{
    if (const auto end = reinterpret_cast<Call>(m_ready ? m_library.resolve("nvmlShutdown") : nullptr)) {
        end();
    }
}

GraphicsValues NvidiaLibrary::read(const QString &address)
{
    GraphicsValues result;
    if (!m_ready) {
        return result;
    }
    const auto findDevice = reinterpret_cast<FindDevice>(m_library.resolve("nvmlDeviceGetHandleByPciBusId_v2"));
    const auto readUtilization = reinterpret_cast<ReadUtilization>(m_library.resolve("nvmlDeviceGetUtilizationRates"));
    const auto readTemperature = reinterpret_cast<ReadTemperature>(m_library.resolve("nvmlDeviceGetTemperature"));
    Device *device = nullptr;
    if (findDevice == nullptr || findDevice(address.toLatin1().constData(), &device) != 0) {
        return result;
    }
    if (Utilization usage{}; readUtilization != nullptr && readUtilization(device, &usage) == 0) {
        result.usage = int(std::min(usage.processor, 100U));
    }
    if (unsigned int degrees = 0;
        readTemperature != nullptr && readTemperature(device, sensorOfTheProcessor, &degrees) == 0) {
        result.degrees = int(degrees);
    }
    return result;
}
} // namespace Orla
