#include "folder_size.h"

#include "home_files.h"

#include <QDir>
#include <QFileInfo>

#include <numeric>

namespace Orla
{
void FolderSize::setFiles(const QList<QUrl> &files)
{
    if (files != m_files) {
        m_files = files;
        Q_EMIT filesChanged();
        measure();
    }
}

void FolderSize::measure()
{
    m_work.request_stop();
    ++m_round;
    m_bytes = 0;
    QStringList folders;
    for (const QUrl &file : std::as_const(m_files)) {
        const QFileInfo info(file.toLocalFile());
        if (file.isLocalFile() && info.isDir() && !info.isSymLink()) {
            folders.append(info.filePath());
        } else if (info.exists()) {
            m_bytes += info.size();
        }
    }
    m_isMeasuring = !folders.isEmpty();
    Q_EMIT changed();
    if (!m_isMeasuring) {
        return;
    }
    m_work = std::jthread([this, folders, round = m_round, first = m_bytes](const std::stop_token &stop) {
        qint64 before = first;
        const auto tell = [&](qint64 bytes, bool isLast) {
            QMetaObject::invokeMethod(
                this,
                [this, round, bytes, isLast] {
                    if (round == m_round) {
                        m_bytes = bytes;
                        m_isMeasuring = !isLast;
                        Q_EMIT changed();
                    }
                },
                Qt::QueuedConnection);
        };
        const auto sum = [](const FileSizes &sizes) { return std::reduce(sizes.bytes.begin(), sizes.bytes.end()); };
        for (const QString &folder : folders) {
            // What programs hide in the home is not of the person.
            before += sum(measureFiles(
                folder, stop, [&](const FileSizes &sizes) { tell(before + sum(sizes), false); },
                folder != QDir::homePath()));
        }
        if (!stop.stop_requested()) {
            tell(before, true);
        }
    });
}
} // namespace Orla
