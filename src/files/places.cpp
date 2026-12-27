#include "places.h"

#include "app_search.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QStandardPaths>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
QUrl folderUrl(const QString &path)
{
    return QUrl::fromLocalFile(QDir::cleanPath(path));
}

QUrl plain(const QUrl &url)
{
    return url.adjusted(QUrl::StripTrailingSlash | QUrl::NormalizePathSegments);
}

QVariantMap step(const QString &name, const QUrl &url)
{
    return {{u"name"_s, name}, {u"url"_s, url}};
}
} // namespace

Places::Places(QObject *parent) : QObject(parent)
{
    using enum QStandardPaths::StandardLocation;
    m_all.append({.id = u"home"_s, .name = tr("Home"), .symbol = u"home"_s, .url = home()});
    const auto add = [this](const QString &id, const QString &name, const QString &symbol,
                            QStandardPaths::StandardLocation location) {
        const QUrl url = folderUrl(QStandardPaths::writableLocation(location));
        // A person without one of them has the home in its place.
        if (url != home() && QFileInfo(url.toLocalFile()).isDir()) {
            m_all.append({.id = id, .name = name, .symbol = symbol, .url = url});
        }
    };
    add(u"desktop"_s, tr("Desktop"), u"desktop"_s, DesktopLocation);
    add(u"documents"_s, tr("Documents"), u"doc"_s, DocumentsLocation);
    add(u"downloads"_s, tr("Downloads"), u"download"_s, DownloadLocation);
    add(u"pictures"_s, tr("Pictures"), u"image"_s, PicturesLocation);
    add(u"videos"_s, tr("Videos"), u"video"_s, MoviesLocation);
    add(u"music"_s, tr("Music"), u"music"_s, MusicLocation);
    m_all.append({.id = u"trash"_s, .name = tr("Trash"), .symbol = u"trash"_s, .url = trash()});
}

QUrl Places::home()
{
    return folderUrl(QDir::homePath());
}

QUrl Places::trash()
{
    return QUrl(u"trash:/"_s);
}

QUrl Places::folder(const QString &id) const
{
    const auto found = std::ranges::find(m_all, id, &Place::id);
    return found == m_all.end() ? QUrl() : found->url;
}

QString Places::placeOf(const QUrl &folder) const
{
    if (isInTrash(folder) && parentOf(folder).isEmpty()) {
        return u"trash"_s;
    }
    const auto found = std::ranges::find(m_all, plain(folder), &Place::url);
    return found == m_all.end() ? QString() : found->id;
}

bool Places::isInTrash(const QUrl &url)
{
    return url.scheme() == "trash"_L1;
}

bool Places::isPlace(const QUrl &url) const
{
    return !placeOf(url).isEmpty();
}

FileEntry Places::entryOf(const QUrl &folder) const
{
    FileEntry entry;
    if (folder.isLocalFile()) {
        entry = fileEntry(QFileInfo(folder.toLocalFile()));
    } else {
        entry.url = folder;
        entry.kind = u"folder"_s;
        entry.typeName = QCoreApplication::translate("Orla::FileEntry", "Folder");
    }
    if (!entry.kind.isEmpty()) {
        entry.name = nameOf(folder);
    }
    return entry;
}

QString Places::nameOf(const QUrl &folder) const
{
    const QString id = placeOf(folder);
    const auto found = std::ranges::find(m_all, id, &Place::id);
    if (found != m_all.end()) {
        return found->name;
    }
    const QString name = plain(folder).fileName();
    return name.isEmpty() ? tr("Computer") : name;
}

QUrl Places::parentOf(const QUrl &folder)
{
    const QUrl here = plain(folder);
    if (here.path().isEmpty() || here.path() == "/"_L1) {
        return {};
    }
    return plain(here.adjusted(QUrl::RemoveFilename));
}

QVariantList Places::steps(const QUrl &folder, const QString &drive, const QString &driveName) const
{
    QVariantList result;
    const QUrl start = drive.isEmpty() ? QUrl() : folderUrl(drive);
    for (QUrl here = plain(folder); !here.isEmpty(); here = parentOf(here)) {
        const bool isDrive = !start.isEmpty() && here == start;
        result.prepend(step(isDrive ? driveName : nameOf(here), here));
        // What is above the home or a drive says nothing to who is inside of it.
        if (here == home() || isDrive) {
            break;
        }
    }
    // As the prototype has it, although it is not a folder of the home.
    if (isInTrash(folder)) {
        result.prepend(step(nameOf(home()), home()));
    }
    return result;
}

QString Places::shortPath(const QString &path)
{
    const QString home = QDir::homePath();
    if (path == home) {
        return u"~"_s;
    }
    return path.startsWith(home + u'/') ? u'~' + path.sliced(home.size()) : path;
}

QUrl Places::urlOf(const QString &path)
{
    return folderUrl(path);
}

QString Places::path(const QUrl &folder)
{
    if (folder.isLocalFile()) {
        return shortPath(QDir::cleanPath(folder.toLocalFile()));
    }
    const QString inside = plain(folder).path();
    return tr("Trash") + (inside == "/"_L1 ? QString() : inside);
}

bool Places::same(const QUrl &one, const QUrl &other)
{
    return !one.isEmpty() && one.matches(other, QUrl::StripTrailingSlash);
}

bool Places::isInside(const QUrl &url, const QString &folder)
{
    const QUrl start = QUrl::fromLocalFile(folder);
    return !folder.isEmpty() && (same(url, start) || start.isParentOf(url));
}

QUrl Places::find(const QString &path, const QUrl &from)
{
    QString wanted = path.trimmed();
    if (wanted.startsWith("file:"_L1)) {
        wanted = QUrl(wanted).toLocalFile();
    }
    if (wanted.isEmpty() || wanted == "~"_L1) {
        return home();
    }
    if (wanted.startsWith("~/"_L1)) {
        wanted = QDir::homePath() + wanted.sliced(1);
    } else if (!wanted.startsWith(u'/')) {
        wanted = (from.isLocalFile() ? from.toLocalFile() : QDir::homePath()) + u'/' + wanted;
    }
    QString found = u"/"_s;
    const QStringList parts = QDir::cleanPath(wanted).split(u'/', Qt::SkipEmptyParts);
    for (const QString &part : parts) {
        const QDir here(found);
        if (QFileInfo::exists(here.filePath(part))) {
            found = here.filePath(part);
            continue;
        }
        QStringList similar = here.entryList(QDir::AllEntries | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot);
        similar.removeIf([&part](const QString &name) { return folded(name) != folded(part); });
        if (similar.size() != 1) {
            return {};
        }
        found = here.filePath(similar.constFirst());
    }
    return folderUrl(found);
}
} // namespace Orla
