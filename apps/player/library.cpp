#include "library.h"

#include <QElapsedTimer>
#include <QFileInfo>
#include <QFutureWatcher>
#include <QPromise>
#include <QQmlEngine>
#include <QtConcurrentRun>

#include <algorithm>
#include <utility>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
// More changes than this at once, and the list is made again instead of moving line by line.
constexpr qsizetype manyChanges = 64;
constexpr qint64 often = 300; // Milliseconds between two groups of tracks.

QStandardPaths::StandardLocation homeOf(bool videos)
{
    return videos ? QStandardPaths::MoviesLocation : QStandardPaths::MusicLocation;
}

void readAll(QPromise<QList<Track>> &promise, const QList<FileEntry> &files)
{
    QList<Track> some;
    QElapsedTimer time;
    time.start();
    for (const FileEntry &file : files) {
        if (promise.isCanceled()) {
            return;
        }
        some.append(readTrack(file));
        if (time.elapsed() >= often) {
            promise.addResult(std::exchange(some, {}));
            time.restart();
        }
    }
    promise.addResult(some);
}
} // namespace

Library::Library(QObject *parent) : QAbstractListModel(parent), m_music(isTrackName), m_films(isTrackName)
{
    m_collator.setNumericMode(true);
    m_collator.setCaseSensitivity(Qt::CaseInsensitive);
    m_reader.setMaxThreadCount(1);
    const auto follow = [this](FolderSearch &search, Source &source, bool videos) {
        connect(&search, &FolderSearch::foundSome, this,
                [this, &source](const QList<FileEntry> &files) { take(source, files, false); });
        connect(&search, &FolderSearch::found, this,
                [this, &source](const QList<FileEntry> &files) { take(source, files, true); });
        const QString folder = FolderSearch::ownFolder(homeOf(videos));
        source.isKnown = folder.isEmpty();
        search.setFolder(folder, FolderSearch::allFolders);
    };
    follow(m_music, m_ofMusic, false);
    follow(m_films, m_ofFilms, true);
    finish();
}

Library::~Library()
{
    Q_EMIT stopped();
    m_reader.waitForDone();
}

Library *Library::create(QQmlEngine *engine, QJSEngine *)
{
    return new Library(engine);
}

int Library::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : count();
}

QHash<int, QByteArray> Library::roleNames() const
{
    return {{Entry, "entry"}, {Kind, "kind"}};
}

QVariant Library::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid)) {
        return {};
    }
    const Track &track = m_rows.at(static_cast<std::size_t>(index.row())).track;
    switch (role) {
    case Qt::DisplayRole:
        return track.title;
    case Entry:
        return QVariant::fromValue(track);
    case Kind:
        return track.video ? u"video"_s : u"audio"_s;
    default:
        return {};
    }
}

QList<QUrl> Library::all() const
{
    QList<QUrl> result;
    result.reserve(count());
    std::ranges::transform(m_rows, std::back_inserter(result), [](const Row &one) { return one.track.url; });
    return result;
}

Track Library::find(const QUrl &file) const
{
    if (const auto known = m_tracks.constFind(file); known != m_tracks.cend()) {
        return *known;
    }
    if (const auto awaited = m_awaited.constFind(file); awaited != m_awaited.cend()) {
        return *awaited;
    }
    return file.isEmpty() ? Track() : plainTrack({.url = file, .name = file.fileName()});
}

Track Library::track(int row) const
{
    return row >= 0 && row < count() ? m_rows.at(static_cast<std::size_t>(row)).track : Track();
}

int Library::rowOf(const QUrl &file) const
{
    const auto known = m_tracks.constFind(file);
    if (known == m_tracks.cend()) {
        return -1;
    }
    return static_cast<int>(std::ranges::lower_bound(m_rows, rowFor(*known), isBefore) - m_rows.cbegin());
}

void Library::welcome(const QList<QUrl> &files)
{
    QList<FileEntry> guests;
    for (const QUrl &one : files) {
        if (!isWanted(one)) {
            guests.append(fileEntry(QFileInfo(one.toLocalFile())));
        }
    }
    take(m_guests, guests, false);
}

void Library::learnLength(const QUrl &file, qint64 length)
{
    if (const int row = rowOf(file); row >= 0) {
        m_rows[static_cast<std::size_t>(row)].track.length = length;
        m_tracks[file].length = length;
        Q_EMIT dataChanged(index(row), index(row));
        Q_EMIT trackChanged(file);
    }
}

QList<QUrl> Library::among(const QList<QUrl> &files)
{
    QList<QUrl> result;
    std::ranges::copy_if(files, std::back_inserter(result),
                         [](const QUrl &one) { return one.isLocalFile() && isTrack(one.toLocalFile()); });
    return result;
}

bool Library::isHome(const QUrl &file)
{
    const QString folder = FolderSearch::ownFolder(homeOf(isVideo(file)));
    return !folder.isEmpty() && file.toLocalFile().startsWith(folder + u'/');
}

bool Library::isVideo(const QUrl &file)
{
    return isVideoName(file.fileName());
}

QUrl Library::folderForNew(bool videos)
{
    return FolderSearch::madeFolder(homeOf(videos));
}

bool Library::isWanted(const QUrl &file) const
{
    return m_ofMusic.files.contains(file) || m_ofFilms.files.contains(file) || m_guests.files.contains(file);
}

void Library::take(Source &source, const QList<FileEntry> &files, bool isAll)
{
    QSet<QUrl> gone;
    if (isAll) {
        gone = std::exchange(source.files, {});
        source.isKnown = true;
    }
    QList<FileEntry> others;
    for (const FileEntry &file : files) {
        source.files.insert(file.url);
        const auto isSame = [&file](const QHash<QUrl, Track> &tracks) {
            const auto known = tracks.constFind(file.url);
            return known != tracks.cend() && known->modified == file.modified && known->size == file.size;
        };
        if (!isSame(m_tracks) && !isSame(m_awaited)) {
            m_awaited.insert(file.url, plainTrack(file));
            others.append(file);
        }
    }
    gone.removeIf([this](const QUrl &one) { return isWanted(one); });
    removeAll(gone);
    read(others);
    finish();
}

void Library::read(const QList<FileEntry> &files)
{
    if (files.isEmpty()) {
        return;
    }
    ++m_readings;
    auto *work = new QFutureWatcher<QList<Track>>(this);
    connect(work, &QFutureWatcherBase::resultReadyAt, this, [this, work](int index) { put(work->resultAt(index)); });
    connect(work, &QFutureWatcherBase::finished, this, [this, work] {
        work->deleteLater();
        --m_readings;
        finish();
    });
    connect(this, &Library::stopped, work, &QFutureWatcherBase::cancel);
    work->setFuture(QtConcurrent::run(&m_reader, readAll, files));
}

Library::Row Library::rowFor(const Track &track) const
{
    return {.track = track, .key = m_collator.sortKey(track.title)};
}

bool Library::isBefore(const Row &one, const Row &other)
{
    if (one.track.video != other.track.video) {
        return other.track.video;
    }
    if (const int order = one.key.compare(other.key); order != 0) {
        return order < 0;
    }
    return std::tie(one.track.by, one.track.url) < std::tie(other.track.by, other.track.url);
}

void Library::insertRow(const Track &track)
{
    const Row row = rowFor(track);
    const auto place = std::ranges::lower_bound(m_rows, row, isBefore);
    const int number = static_cast<int>(place - m_rows.begin());
    beginInsertRows({}, number, number);
    m_rows.insert(place, row);
    m_tracks.insert(track.url, track);
    endInsertRows();
}

void Library::removeRow(int row)
{
    beginRemoveRows({}, row, row);
    m_tracks.remove(track(row).url);
    m_rows.erase(m_rows.begin() + row);
    endRemoveRows();
}

void Library::put(const QList<Track> &tracks)
{
    QList<Track> wanted;
    for (const Track &one : tracks) {
        // Another reading of the same file may already be on its way.
        if (const auto awaited = m_awaited.constFind(one.url);
            awaited != m_awaited.cend() && awaited->modified == one.modified && awaited->size == one.size) {
            m_awaited.erase(awaited);
        }
        if (isWanted(one.url)) {
            wanted.append(one);
        }
    }
    if (wanted.size() > manyChanges) {
        beginResetModel();
        QSet<QUrl> old;
        for (const Track &one : std::as_const(wanted)) {
            if (m_tracks.contains(one.url)) {
                old.insert(one.url);
            }
            m_tracks.insert(one.url, one);
        }
        std::erase_if(m_rows, [&old](const Row &row) { return old.contains(row.track.url); });
        std::ranges::transform(wanted, std::back_inserter(m_rows), [this](const Track &one) { return rowFor(one); });
        std::ranges::sort(m_rows, isBefore);
        endResetModel();
    } else {
        for (const Track &one : std::as_const(wanted)) {
            if (const int row = rowOf(one.url); row < 0) {
                insertRow(one);
            } else if (track(row).title == one.title && track(row).by == one.by) {
                m_rows[static_cast<std::size_t>(row)].track = one;
                m_tracks.insert(one.url, one);
                Q_EMIT dataChanged(index(row), index(row));
            } else {
                removeRow(row);
                insertRow(one);
            }
        }
    }
    for (const Track &one : std::as_const(wanted)) {
        Q_EMIT trackChanged(one.url);
    }
    finish();
}

void Library::removeAll(const QSet<QUrl> &files)
{
    m_awaited.removeIf([&files](const std::pair<const QUrl &, Track &> &one) { return files.contains(one.first); });
    if (files.size() > manyChanges) {
        beginResetModel();
        std::erase_if(m_rows, [&files](const Row &row) { return files.contains(row.track.url); });
        m_tracks.removeIf([&files](const std::pair<const QUrl &, Track &> &one) { return files.contains(one.first); });
        endResetModel();
        return;
    }
    for (const QUrl &one : files) {
        if (const int row = rowOf(one); row >= 0) {
            removeRow(row);
        }
    }
}

void Library::finish()
{
    m_videos = static_cast<int>(std::ranges::count_if(m_rows, [](const Row &one) { return one.track.video; }));
    m_isLoading = !m_ofMusic.isKnown || !m_ofFilms.isKnown || m_readings > 0;
    Q_EMIT changed();
}
} // namespace Orla
