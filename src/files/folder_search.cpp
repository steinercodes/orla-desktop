#include "folder_search.h"

#include "file_walk.h"

#include <QDir>
#include <QElapsedTimer>
#include <QSet>

#include <chrono>

using namespace Qt::StringLiterals;
using namespace std::chrono_literals;

namespace Orla
{
namespace
{
constexpr auto pauseOfChanges = 300ms;
constexpr qint64 often = 400;     // Milliseconds between two groups of files.
constexpr int mostWatched = 2000; // Folders. The system only has some for each person.
} // namespace

FolderSearch::FolderSearch(Kind isWanted, QObject *parent) : QObject(parent), m_isWanted(isWanted)
{
    m_pause.setSingleShot(true);
    m_pause.setInterval(pauseOfChanges);
    connect(&m_pause, &QTimer::timeout, this, &FolderSearch::look);
    const auto wait = [this] {
        // Not again and again while many files arrive: the ones that are here are shown meanwhile.
        if (!m_pause.isActive()) {
            m_pause.start();
        }
    };
    connect(&m_watch, &KDirWatch::dirty, this, wait);
    connect(&m_watch, &KDirWatch::created, this, wait);
    connect(&m_watch, &KDirWatch::deleted, this, wait);
}

QString FolderSearch::ownFolder(QStandardPaths::StandardLocation location)
{
    const QString folder = QDir::cleanPath(QStandardPaths::writableLocation(location));
    return folder == QDir::cleanPath(QDir::homePath()) ? QString() : folder;
}

QUrl FolderSearch::madeFolder(QStandardPaths::StandardLocation location)
{
    const QString folder = ownFolder(location);
    return !folder.isEmpty() && QDir().mkpath(folder) ? QUrl::fromLocalFile(folder) : QUrl();
}

void FolderSearch::setFolder(const QString &folder, int depth)
{
    if (folder == m_folder && depth == m_depth) {
        return;
    }
    m_folder = folder;
    m_depth = depth;
    watch(folder.isEmpty() ? QStringList() : QStringList{folder});
    look();
}

void FolderSearch::look()
{
    m_pause.stop();
    ++m_round;
    m_work.request_stop();
    if (m_folder.isEmpty()) {
        return;
    }
    m_work = std::jthread([this, isWanted = m_isWanted, round = m_round, folder = m_folder,
                           depth = m_depth](const std::stop_token &stop) {
        QList<FileEntry> all;
        QStringList folders{folder};
        qsizetype sent = 0;
        QElapsedTimer time;
        time.start();
        walkFiles(folder, depth, false, stop, [&](const QFileInfo &info) {
            if (info.isDir()) {
                if (depth != 0 && !info.isSymLink()) {
                    folders.append(info.filePath());
                }
            } else if (isWanted(info.fileName()) && info.isFile()) {
                all.append(fileEntry(info));
            }
            if (time.elapsed() >= often && all.size() > sent) {
                QMetaObject::invokeMethod(
                    this,
                    [this, round, some = all.sliced(sent)] {
                        if (round == m_round) {
                            Q_EMIT foundSome(some);
                        }
                    },
                    Qt::QueuedConnection);
                sent = all.size();
                time.restart();
            }
            return all.size() < most;
        });
        if (stop.stop_requested()) {
            return;
        }
        QMetaObject::invokeMethod(
            this,
            [this, round, all, folders] {
                if (round == m_round) {
                    watch(folders);
                    Q_EMIT found(all, all.size() >= most);
                }
            },
            Qt::QueuedConnection);
    });
}

void FolderSearch::watch(const QStringList &folders)
{
    const QStringList wanted = folders.first(qMin(folders.size(), qsizetype{mostWatched}));
    const QSet<QString> before(m_watched.cbegin(), m_watched.cend());
    const QSet<QString> after(wanted.cbegin(), wanted.cend());
    for (const QString &one : std::as_const(m_watched)) {
        if (!after.contains(one)) {
            m_watch.removeDir(one);
        }
    }
    for (const QString &one : wanted) {
        if (!before.contains(one)) {
            m_watch.addDir(one);
            // Something may have changed there after it was read, and before now.
            m_pause.start();
        }
    }
    m_watched = wanted;
}
} // namespace Orla
