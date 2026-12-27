#include "load_reader.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
// The drivers that know the temperature of the whole processor, as the first of their sensors.
constexpr std::array processorDrivers{"coretemp"_L1, "k10temp"_L1, "zenpower"_L1, "cpu_thermal"_L1};

int percent(double part, double all)
{
    return all <= 0 ? -1 : std::clamp(int(std::lround(100 * part / all)), 0, 100);
}

QStringList entries(const QString &folder, const QString &pattern)
{
    return QDir(folder).entryList({pattern}, QDir::Dirs | QDir::NoDotAndDotDot);
}
} // namespace

LoadReader::LoadReader(QString root, ReadNvidia readNvidia)
    : m_root(std::move(root)), m_readNvidia(std::move(readNvidia))
{
}

QString LoadReader::text(const QString &path) const
{
    QFile file(m_root + path);
    return file.open(QIODevice::ReadOnly) ? QString::fromLatin1(file.readAll()).trimmed() : QString();
}

int LoadReader::processorUsage()
{
    // "cpu  user nice system idle iowait irq softirq steal guest guest_nice", where the first two have the guests too.
    const QStringList fields = text(u"/proc/stat"_s).section(u'\n', 0, 0).split(u' ', Qt::SkipEmptyParts);
    if (fields.size() < 5 || fields.constFirst() != "cpu"_L1) {
        return -1;
    }
    qint64 total = 0;
    for (const QString &field : fields.mid(1, 8)) {
        total += field.toLongLong();
    }
    const qint64 busy = total - fields.at(4).toLongLong() - fields.value(5).toLongLong();
    const qint64 lastBusy = std::exchange(m_busy, busy);
    const qint64 lastTotal = std::exchange(m_total, total);
    return lastTotal == 0 ? -1 : percent(double(busy - lastBusy), double(total - lastTotal));
}

int LoadReader::memoryUsage() const
{
    const QString all = text(u"/proc/meminfo"_s);
    const auto amount = [&all](const QString &name) {
        static const QRegularExpression line(u"^(\\w+): +(\\d+) kB$"_s, QRegularExpression::MultilineOption);
        for (const QRegularExpressionMatch &match : line.globalMatch(all)) {
            if (match.capturedView(1) == name) {
                return match.capturedView(2).toDouble();
            }
        }
        return -1.0;
    };
    const double total = amount(u"MemTotal"_s);
    const double available = amount(u"MemAvailable"_s);
    return available < 0 ? -1 : percent(total - available, total);
}

int LoadReader::degrees(const QString &sensor) const
{
    bool known = false;
    const int value = text(sensor).toInt(&known);
    // A sensor that is not connected may tell anything.
    return known && value > 0 && value < 150'000 ? int(std::lround(value / 1000.0)) : -1;
}

GraphicsValues LoadReader::graphics() const
{
    struct Card {
        QString folder;
        bool first; // The one that the computer started with.
    };
    const QString all = u"/sys/class/drm/"_s;
    QList<Card> cards;
    static const QRegularExpression onlyCard(u"^card\\d+$"_s);
    const QStringList names = entries(m_root + all, u"card*"_s);
    for (const QString &name : names.filter(onlyCard)) {
        const QString folder = all + name + "/device"_L1;
        const bool first = text(folder + "/boot_vga"_L1) == "1"_L1;
        const auto isConnected = [this, &all](const QString &screen) {
            return text(all + screen + "/status"_L1) == "connected"_L1;
        };
        // A second card that nobody uses goes to sleep, and each question would wake it up and spend battery.
        if (first || text(folder + "/power/control"_L1) != "auto"_L1 ||
            std::ranges::any_of(names.filter(name + u'-'), isConnected)) {
            cards.append({.folder = folder, .first = first});
        }
    }
    std::ranges::stable_partition(cards, &Card::first);

    GraphicsValues warm;
    for (const Card &card : std::as_const(cards)) {
        GraphicsValues values;
        if (m_readNvidia && text(card.folder + "/vendor"_L1) == "0x10de"_L1) {
            values = m_readNvidia(QFileInfo(m_root + card.folder).canonicalFilePath().section(u'/', -1));
        } else {
            bool known = false;
            const int usage = text(card.folder + "/gpu_busy_percent"_L1).toInt(&known);
            values.usage = known ? std::clamp(usage, 0, 100) : -1;
        }
        const QString sensors = card.folder + "/hwmon/"_L1;
        for (const QString &sensor : entries(m_root + sensors, u"hwmon*"_s)) {
            values.degrees = values.degrees < 0 ? degrees(sensors + sensor + "/temp1_input"_L1) : values.degrees;
        }
        if (values.usage >= 0) {
            return values;
        }
        warm = warm.degrees < 0 ? values : warm;
    }
    return warm;
}

LoadValues LoadReader::read()
{
    const GraphicsValues card = graphics();
    LoadValues result{.processor = processorUsage(), .memory = memoryUsage(), .graphics = card.usage};

    int processor = -1;
    int board = -1;
    const bool readsDisc = m_untilDisc <= 0;
    m_untilDisc = (readsDisc ? discPace : m_untilDisc) - 1;
    m_disc = readsDisc ? -1 : m_disc;
    const QString all = u"/sys/class/hwmon/"_s;
    for (const QString &name : entries(m_root + all, u"hwmon*"_s)) {
        const QString driver = text(all + name + "/name"_L1);
        const QString sensor = all + name + "/temp1_input"_L1;
        if (processor < 0 && std::ranges::contains(processorDrivers, driver)) {
            processor = degrees(sensor);
        } else if (readsDisc && m_disc < 0 && driver == "nvme"_L1) {
            m_disc = degrees(sensor);
        } else if (board < 0 && driver == "acpitz"_L1) {
            board = degrees(sensor);
        }
    }
    const std::array parts{
        PartTemperature{.part = u"processor"_s, .degrees = processor},
        PartTemperature{.part = u"graphics"_s, .degrees = card.degrees},
        PartTemperature{.part = u"disc"_s, .degrees = m_disc},
        PartTemperature{.part = u"board"_s, .degrees = board},
    };
    for (const PartTemperature &one : parts) {
        if (one.degrees >= 0 && result.temperatures.size() < mostTemperatures) {
            result.temperatures.append(one);
        }
    }
    return result;
}
} // namespace Orla
