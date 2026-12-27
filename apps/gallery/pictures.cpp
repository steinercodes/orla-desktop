#include "pictures.h"

#include "picture_file.h"

#include <QFileInfo>
#include <QQmlEngine>
#include <QStandardPaths>
#include <QtConcurrentRun>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
constexpr qint64 mostMovingBytes = qint64{64} * 1024 * 1024;
} // namespace

Pictures::Pictures(const QString &file, QObject *parent) : QObject(parent), m_search(isPictureName), m_favorites(file)
{
    connect(&m_search, &FolderSearch::foundSome, this, &Pictures::add);
    connect(&m_search, &FolderSearch::found, this, &Pictures::take);
    m_search.setFolder(usualFolder(), FolderSearch::allFolders);
    if (usualFolder().isEmpty()) {
        take({}, false);
    }
}

Pictures *Pictures::create(QQmlEngine *engine, QJSEngine *)
{
    return new Pictures(Favorites::usualFile(), engine);
}

QString Pictures::usualFolder()
{
    return FolderSearch::ownFolder(QStandardPaths::PicturesLocation);
}

QUrl Pictures::folderForNew()
{
    return FolderSearch::madeFolder(QStandardPaths::PicturesLocation);
}

QStringList Pictures::types()
{
    return pictureTypes();
}

QList<FileEntry> Pictures::favorites() const
{
    QList<FileEntry> result = m_marked;
    for (const FileEntry &one : m_wallpapers) {
        if (m_favorites.contains(one.url)) {
            result.append(one);
        }
    }
    return result;
}

void Pictures::setWallpapers(const QList<FileEntry> &wallpapers)
{
    if (wallpapers != m_wallpapers) {
        m_wallpapers = wallpapers;
        Q_EMIT changed();
    }
}

void Pictures::setFavorite(const QUrl &picture, bool favorite)
{
    if (!m_favorites.set(picture, favorite)) {
        Q_EMIT markFailed();
        return;
    }
    if (picture.isLocalFile()) {
        m_marked.removeIf([&picture](const FileEntry &one) { return one.url == picture; });
        if (favorite) {
            m_marked.append(m_own.value(picture, fileEntry(QFileInfo(picture.toLocalFile()))));
        }
    }
    ++m_round; // What is being followed does not know it.
    ++m_markRound;
    Q_EMIT changed();
}

void Pictures::leave(const QUrl &picture)
{
    m_leaving.insert(picture);
    m_own.remove(picture);
    m_marked.removeIf([&picture](const FileEntry &one) { return one.url == picture; });
    Q_EMIT changed();
}

void Pictures::look()
{
    m_leaving.clear();
    // Somebody may have made the folder since then.
    m_search.setFolder(usualFolder(), FolderSearch::allFolders);
    m_search.look();
}

bool Pictures::isHere(const QUrl &file)
{
    const QString folder = usualFolder();
    return !folder.isEmpty() && file.toLocalFile().startsWith(folder + u'/');
}

QList<QUrl> Pictures::found(const QList<QUrl> &files)
{
    QList<QUrl> result;
    std::ranges::copy_if(files, std::back_inserter(result),
                         [](const QUrl &one) { return one.isLocalFile() && QFileInfo(one.toLocalFile()).isFile(); });
    return result;
}

QList<QUrl> Pictures::among(const QList<QUrl> &files)
{
    QList<QUrl> result;
    std::ranges::copy_if(files, std::back_inserter(result), [](const QUrl &one) {
        return one.isLocalFile() && isPictureName(one.fileName()) && QFileInfo(one.toLocalFile()).isFile();
    });
    return result;
}

bool Pictures::moves(const QUrl &picture)
{
    const QFileInfo file(picture.toLocalFile());
    return picture.isLocalFile() && file.suffix().compare("gif"_L1, Qt::CaseInsensitive) == 0 &&
           file.size() <= mostMovingBytes && pictureFormat(file.filePath()) == "gif";
}

void Pictures::add(const QList<FileEntry> &pictures)
{
    for (const FileEntry &one : pictures) {
        if (!m_leaving.contains(one.url)) {
            m_own.insert(one.url, one);
        }
    }
    Q_EMIT changed();
}

void Pictures::take(const QList<FileEntry> &pictures, bool isCut)
{
    QHash<QUrl, FileEntry> next;
    next.reserve(pictures.size());
    QSet<QUrl> leaving;
    for (const FileEntry &one : pictures) {
        if (m_leaving.contains(one.url)) {
            leaving.insert(one.url);
        } else {
            next.insert(one.url, one);
        }
    }
    // The others are gone. If one of them comes back, it is welcome.
    m_leaving = std::move(leaving);
    const bool isOther = next != m_own || isCut != m_isCut || m_isLoading;
    m_own = std::move(next);
    m_isCut = isCut;
    m_isLoading = false;
    if (isOther) {
        Q_EMIT changed();
    }
    follow();
}

void Pictures::follow()
{
    if (m_favorites.marks().isEmpty()) {
        return;
    }
    QtConcurrent::run(&Favorites::follow, m_favorites.marks(), m_own.values(), QDate::currentDate())
        .then(this, [this, round = ++m_round](const Favorites::Followed &now) {
            if (round != m_round) {
                return;
            }
            m_favorites.take(now.marks);
            m_marked = now.pictures;
            m_marked.removeIf([this](const FileEntry &one) { return m_leaving.contains(one.url); });
            ++m_markRound;
            Q_EMIT changed();
        });
}
} // namespace Orla
