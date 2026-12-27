#pragma once

#include <QList>
#include <QObject>
#include <QString>
#include <QtQmlIntegration/qqmlintegration.h>

#include <functional>

namespace Orla
{
// How warm a part of the computer is: "processor", "graphics", "disc" or "board".
struct PartTemperature {
    Q_GADGET
    QML_VALUE_TYPE(partTemperature)
    Q_PROPERTY(QString part MEMBER part)
    Q_PROPERTY(int degrees MEMBER degrees)

public:
    QString part{};
    int degrees = 0; // Celsius.

    bool operator==(const PartTemperature &) const = default;
};

// In percent, and -1 for what this computer does not tell.
struct LoadValues {
    int processor = -1;
    int memory = -1;
    int graphics = -1;
    QList<PartTemperature> temperatures{}; // At most three.

    bool operator==(const LoadValues &) const = default;
};

// Of a graphics card, with -1 for what it does not tell.
struct GraphicsValues {
    int usage = -1;
    int degrees = -1;
};

// What the kernel tells to every program about the work of the computer, in /proc and /sys. Reading may take a moment,
// so this belongs to a thread that is not the one of the interface.
class LoadReader
{
public:
    // By its address, such as "0000:01:00.0".
    using ReadNvidia = std::function<GraphicsValues(const QString &)>;

    static constexpr int mostTemperatures = 3;
    static constexpr int discPace =
        10; // Readings from one temperature of the disc to the next: each one is work for it.

    // "root" is another folder in the tests.
    explicit LoadReader(QString root = {}, ReadNvidia readNvidia = {});

    // The use of the processor is the one since the last reading, and the first one does not have it.
    [[nodiscard]] LoadValues read();

private:
    [[nodiscard]] QString text(const QString &path) const;
    [[nodiscard]] int processorUsage();
    [[nodiscard]] int memoryUsage() const;
    [[nodiscard]] GraphicsValues graphics() const;
    // In a "temp1_input" of the kernel, or -1.
    [[nodiscard]] int degrees(const QString &sensor) const;

    QString m_root;
    ReadNvidia m_readNvidia;
    qint64 m_busy = 0;
    qint64 m_total = 0;
    int m_disc = -1;
    int m_untilDisc = 0;
};
} // namespace Orla
