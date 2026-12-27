#include "picture_list.h"

#include "picture_file.h"

#include <QFileInfo>

using namespace Qt::StringLiterals;

namespace Orla
{
PictureList::PictureList(QObject *parent) : FileList(parent), m_search(isPictureName)
{
    // The search leaves the hidden ones out, but somebody may ask for one of them.
    setShowsHidden(true);
    connect(&m_search, &FolderSearch::foundSome, this, [this](QList<FileEntry> pictures) {
        pictures.removeIf([this](const FileEntry &one) { return m_leaving.contains(one.url); });
        put(pictures);
    });
    connect(&m_search, &FolderSearch::found, this, [this](QList<FileEntry> pictures) {
        for (const QUrl &one : std::as_const(m_asked)) {
            const QFileInfo file(one.toLocalFile());
            if (file.isFile() && !std::ranges::contains(pictures, one, &FileEntry::url)) {
                pictures.append(fileEntry(file));
            }
        }
        // Those that are gone may come back from the trash.
        m_leaving.removeIf(
            [&pictures](const QUrl &one) { return !std::ranges::contains(pictures, one, &FileEntry::url); });
        take(pictures);
        setLoading(false);
    });
}

void PictureList::setLibrary(Pictures *library)
{
    if (library == m_library) {
        return;
    }
    if (m_library != nullptr) {
        m_library->disconnect(this);
    }
    m_library = library;
    if (library != nullptr) {
        connect(library, &Pictures::changed, this, &PictureList::follow);
    }
    Q_EMIT libraryChanged();
    follow();
}

void PictureList::setAlbum(const QString &album)
{
    if (album != m_album) {
        m_album = album;
        m_search.setFolder({}, 0);
        m_asked.clear();
        m_leaving.clear();
        clearEntries(); // Where the person was in the other one says nothing here.
        Q_EMIT sourceChanged();
        follow();
    }
}

void PictureList::showFiles(const QList<QUrl> &pictures)
{
    m_album.clear();
    m_asked = pictures;
    m_leaving.clear();
    clearEntries();
    Q_EMIT sourceChanged();
    QList<FileEntry> entries;
    for (const QUrl &one : pictures) {
        entries.append(fileEntry(QFileInfo(one.toLocalFile())));
    }
    take(entries);
    const bool isOne = entries.size() == 1;
    setLoading(isOne);
    m_search.setFolder({}, 0); // It may be the same folder, and then it is read again.
    m_search.setFolder(isOne ? QFileInfo(entries.constFirst().path).path() : QString(), 0);
}

void PictureList::leave(const QUrl &picture)
{
    if (m_album.isEmpty()) {
        m_leaving.insert(picture);
    }
    drop({picture});
    if (m_library != nullptr) {
        m_library->leave(picture);
    }
}

void PictureList::look()
{
    m_leaving.clear();
    m_search.look();
    if (m_library != nullptr) {
        m_library->look();
    }
}

void PictureList::follow()
{
    if (m_library == nullptr || m_album.isEmpty()) {
        return;
    }
    if (m_album == "favorites"_L1) {
        take(m_library->favorites());
    } else if (m_album == "wallpapers"_L1) {
        take(m_library->wallpapers());
    } else if (m_album == "own"_L1) {
        take(m_library->own());
    } else if (m_album == "all"_L1) {
        take(m_library->own() + m_library->wallpapers());
    }
    setLoading(m_library->isLoading());
}

void PictureList::take(const QList<FileEntry> &pictures)
{
    QHash<QUrl, FileEntry> next;
    next.reserve(pictures.size());
    for (const FileEntry &one : pictures) {
        if (!m_leaving.contains(one.url)) {
            next.insert(one.url, one);
        }
    }
    QList<QUrl> gone;
    for (int row = 0; row < count(); ++row) {
        const FileEntry before = entry(row);
        const auto now = next.constFind(before.url);
        if (now == next.constEnd()) {
            gone.append(before.url);
        } else if (*now == before) {
            next.erase(now);
        }
    }
    if (!gone.isEmpty()) {
        drop(gone);
    }
    put(next.values());
}

void PictureList::drop(const QList<QUrl> &pictures)
{
    remove(pictures);
    if (selectedEntries().isEmpty()) {
        select(current()); // The next one.
    }
}
} // namespace Orla
