#include "file_search.h"

#include "app_search.h"
#include "file_walk.h"
#include "places.h"

#include <QElapsedTimer>

#include <algorithm>
#include <chrono>

using namespace Qt::StringLiterals;
using namespace std::chrono_literals;

namespace Orla
{
namespace
{
constexpr auto pauseOfWriting = 150ms;
constexpr qint64 often = 150; // Milliseconds between two groups of results.
// A folder with a program in it has many files that nobody wrote.
constexpr int mostLookedAt = 50000;
constexpr int recentDepth = 3;
} // namespace

FileSearch::FileSearch(QObject *parent) : FileList(parent)
{
    m_pause.setSingleShot(true);
    m_pause.setInterval(pauseOfWriting);
    connect(&m_pause, &QTimer::timeout, this, &FileSearch::begin);
    connect(this, &FileList::showsHiddenChanged, this, &FileSearch::repeat);
    connect(this, &FileList::filterChanged, this, &FileSearch::repeat);
}

void FileSearch::setText(const QString &text)
{
    if (text == m_text) {
        return;
    }
    const bool isOther = text.trimmed() != m_text.trimmed();
    m_text = text;
    Q_EMIT textChanged();
    if (isOther) {
        repeat();
    }
}

void FileSearch::setFolder(const QUrl &folder)
{
    if (folder != m_folder) {
        m_folder = folder;
        Q_EMIT folderChanged();
        repeat();
    }
}

void FileSearch::repeat()
{
    ++m_round;
    m_work.request_stop();
    m_isCut = false;
    if (m_text.trimmed().isEmpty() || !m_folder.isLocalFile()) {
        m_pause.stop();
        clearEntries();
        setFirst({});
        setLoading(false);
        return;
    }
    // Those that are still right stay until the next ones are known.
    QList<FileEntry> first = m_first;
    first.removeIf(
        [wanted = folded(m_text.trimmed())](const FileEntry &one) { return !folded(one.name).contains(wanted); });
    setFirst(first);
    setLoading(true);
    m_pause.start();
}

void FileSearch::setFirst(const QList<FileEntry> &entries)
{
    if (entries != m_first) {
        m_first = entries;
        Q_EMIT firstChanged();
    }
}

void FileSearch::begin()
{
    clearEntries();
    m_work = std::jthread([this, round = m_round, folder = m_folder.toLocalFile(), hidden = showsHidden(),
                           limit = m_limit, filter = filter(), onlyFolders = showsOnlyFolders(),
                           wanted = folded(m_text.trimmed())](const std::stop_token &stop) {
        QList<FileEntry> found;
        QElapsedTimer time;
        time.start();
        int total = 0;
        const auto send = [&](bool isLast) {
            QMetaObject::invokeMethod(
                this,
                [this, round, found, isLast, isCut = total >= limit] {
                    if (round == m_round) {
                        put(found);
                        if (isLast || count() > m_first.size()) {
                            QList<FileEntry> first;
                            for (int row = 0; row < count(); ++row) {
                                first.append(entry(row));
                            }
                            setFirst(first);
                        }
                        m_isCut = isCut;
                        setLoading(!isLast);
                    }
                },
                Qt::QueuedConnection);
            found.clear();
            time.restart();
        };
        walkFiles(folder, -1, hidden, stop, [&](const QFileInfo &info) {
            const bool fits = info.isDir() || (!onlyFolders && filter.takes(info.fileName()));
            if (fits && folded(info.fileName()).contains(wanted)) {
                found.append(fileEntry(info));
                ++total;
            }
            if (!found.isEmpty() && time.elapsed() >= often) {
                send(false);
            }
            return total < limit;
        });
        if (!stop.stop_requested()) {
            send(true);
        }
    });
}

RecentFiles::RecentFiles(QObject *parent) : FileList(parent)
{
    setSorting(u"date"_s);
    connect(this, &FileList::filterChanged, this, &RecentFiles::look);
}

void RecentFiles::look()
{
    QStringList folders;
    const QList<Place> places = Places().all();
    for (const Place &place : places) {
        if (place.id != "home"_L1 && place.url.isLocalFile()) {
            folders.append(place.url.toLocalFile());
        }
    }
    setLoading(true);
    m_work = std::jthread(
        [this, round = ++m_round, folders, limit = m_limit, filter = filter()](const std::stop_token &stop) {
            QList<QFileInfo> newest;
            const auto isNewer = [](const QFileInfo &one, const QFileInfo &other) {
                return one.lastModified() > other.lastModified();
            };
            for (const QString &folder : folders) {
                int left = mostLookedAt;
                walkFiles(folder, recentDepth, false, stop, [&](const QFileInfo &info) {
                    if (info.isFile() && !info.isSymLink() && filter.takes(info.fileName())) {
                        newest.insert(std::ranges::upper_bound(newest, info, isNewer), info);
                        newest.resize(qMin(newest.size(), qsizetype{limit}));
                    }
                    return --left > 0;
                });
            }
            if (stop.stop_requested()) {
                return;
            }
            QList<FileEntry> entries;
            for (const QFileInfo &info : std::as_const(newest)) {
                entries.append(fileEntry(info));
            }
            QMetaObject::invokeMethod(
                this,
                [this, round, entries] {
                    if (round != m_round) {
                        return;
                    }
                    QList<QUrl> gone;
                    for (int row = 0; row < count(); ++row) {
                        if (!std::ranges::contains(entries, entry(row).url, &FileEntry::url)) {
                            gone.append(entry(row).url);
                        }
                    }
                    remove(gone);
                    put(entries);
                    setLoading(false);
                },
                Qt::QueuedConnection);
        });
}
} // namespace Orla
