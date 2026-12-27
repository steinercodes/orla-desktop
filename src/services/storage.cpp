#include "storage.h"

#include <QDir>
#include <QFile>
#include <QLocale>
#include <QQmlEngine>
#include <QStorageInfo>
#include <QtConcurrentRun>

#include <algorithm>
#include <numeric>

using namespace Qt::StringLiterals;

namespace Orla
{
Storage::Storage(QString folder, FindPlaces findPlaces, QObject *parent)
    : QObject(parent), m_folder(std::move(folder)), m_findPlaces(std::move(findPlaces))
{
}

Storage *Storage::create(QQmlEngine *engine, QJSEngine *)
{
    return new Storage(QDir::homePath(), &Storage::fixedPlaces, engine);
}

QList<StoragePlace> Storage::fixedPlaces()
{
    const QStorageInfo home(QDir::homePath());
    QList<StoragePlace> found{{.folder = home.rootPath(),
                               .name = home.name(),
                               .system = true,
                               .size = home.bytesTotal(),
                               .free = home.bytesAvailable()}};
    QByteArrayList devices{home.device()};
    // Only the discs are asked how full they are.
    QByteArrayList all;
    for (const auto &[folder, device] : mountedFolders().asKeyValueRange()) {
        if (device.startsWith("/dev/")) {
            all.append(folder);
        }
    }
    std::ranges::sort(all);
    for (const QByteArray &place : std::as_const(all)) {
        const QStorageInfo one(QFile::decodeName(place));
        const QString folder = one.rootPath();
        const bool isStart = folder.startsWith("/boot"_L1) || folder.startsWith("/efi"_L1);
        // What can be taken out is in Discs, and a file that opens as a disc is only a file.
        const bool isOther =
            folder.startsWith("/run/"_L1) || folder.startsWith("/media/"_L1) || one.device().startsWith("/dev/loop");
        if (!one.device().startsWith("/dev/") || devices.contains(one.device()) || isStart || isOther ||
            !one.isReady()) {
            continue;
        }
        devices.append(one.device());
        found.append({.folder = folder, .name = one.name(), .size = one.bytesTotal(), .free = one.bytesAvailable()});
    }
    return found;
}

qint64 Storage::bytes() const
{
    return std::accumulate(m_sizes.bytes.begin(), m_sizes.bytes.end(), qint64{0});
}

void Storage::look()
{
    // Not here: a disc with a defect may take long to answer.
    QtConcurrent::run(m_findPlaces).then(this, [this](const QList<StoragePlace> &places) {
        if (m_places != places) {
            m_places = places;
            Q_EMIT changed();
        }
    });
}

void Storage::measure()
{
    m_work = {}; // Asks the last one to stop, and waits for that.
    const int round = ++m_round;
    m_measuring = true;
    Q_EMIT changed();
    look();
    m_work = std::jthread([this, round, folder = m_folder](const std::stop_token &stop) {
        const auto post = [this, &stop](const std::function<void()> &work) {
            if (!stop.stop_requested()) {
                QMetaObject::invokeMethod(this, work, Qt::QueuedConnection);
            }
        };
        const FileSizes all = measureFiles(
            folder, stop, [&](const FileSizes &sizes) { post([this, round, sizes] { take(round, sizes, false); }); });
        post([this, round, all] { take(round, all, true); });
    });
}

void Storage::stop()
{
    ++m_round;
    m_work.request_stop();
    if (m_measuring) {
        m_measuring = false;
        Q_EMIT changed();
    }
}

void Storage::take(int round, const FileSizes &sizes, bool complete)
{
    if (round != m_round) {
        return;
    }
    // Again from the beginning, it would only seem that something disappeared.
    if (!complete && sizes.count < m_sizes.count) {
        return;
    }
    m_sizes = sizes;
    m_measuring = !complete;
    Q_EMIT changed();
}

// fmtSize of design/orla-core.js, which ends with megabytes.
QString Storage::text(qint64 bytes)
{
    constexpr double step = 1024;
    const auto size = static_cast<double>(bytes);
    if (size < step) {
        return tr("%1 B").arg(bytes);
    }
    QLocale locale;
    locale.setNumberOptions(QLocale::OmitGroupSeparator);
    if (size < step * step) {
        return tr("%1 KB").arg(locale.toString(size / step, 'f', size < 10 * step ? 1 : 0));
    }
    if (size < step * step * step) {
        return tr("%1 MB").arg(locale.toString(size / step / step, 'f', 1));
    }
    if (size < step * step * step * step) {
        return tr("%1 GB").arg(locale.toString(size / step / step / step, 'f', 1));
    }
    return tr("%1 TB").arg(locale.toString(size / step / step / step / step, 'f', 1));
}
} // namespace Orla
