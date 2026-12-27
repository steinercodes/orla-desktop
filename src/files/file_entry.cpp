#include "file_entry.h"

#include <KFileItem>
#include <KService>

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMimeDatabase>
#include <QStandardPaths>
#include <qplatformdefs.h>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
constexpr auto desktopSuffix = ".desktop"_L1;

QString text(const char *source)
{
    return QCoreApplication::translate("Orla::FileEntry", source);
}

// One that is installed, by itself or by a link to it. Any other file can pretend to be an application.
KService::Ptr installedApplication(const QString &path)
{
    if (!path.endsWith(desktopSuffix)) {
        return {};
    }
    const QString real = QFileInfo(path).canonicalFilePath();
    const QStringList places = QStandardPaths::standardLocations(QStandardPaths::ApplicationsLocation);
    for (const QString &place : places) {
        const QString folder = QFileInfo(place).canonicalFilePath();
        if (!folder.isEmpty() && real.startsWith(folder + u'/')) {
            // As the menu of applications calls it: what is in a folder there has the folder in its name.
            return KService::serviceByStorageId(real.sliced(folder.size() + 1).replace(u'/', u'-'));
        }
    }
    return {};
}
void setFolder(FileEntry &entry)
{
    entry.kind = u"folder"_s;
    entry.typeName = nameOfType(u"inode/directory"_s);
}

void setType(FileEntry &entry)
{
    const QMimeType type = QMimeDatabase().mimeTypeForFile(entry.name, QMimeDatabase::MatchExtension);
    entry.kind = kindOfType(type.name());
    entry.typeName = nameOfType(type.name());
}
} // namespace

QString kindOfType(const QString &mimeType)
{
    if (mimeType == "inode/directory"_L1) {
        return u"folder"_s;
    }
    const QMimeType type = QMimeDatabase().mimeTypeForName(mimeType);
    for (const auto kind : {"image"_L1, "audio"_L1, "video"_L1}) {
        if (type.name().startsWith(kind + '/'_L1)) {
            return kind;
        }
    }
    return type.inherits(u"text/plain"_s) ? u"text"_s : u"other"_s;
}

QString nameOfType(const QString &mimeType)
{
    const QString kind = kindOfType(mimeType);
    if (kind == "folder"_L1) {
        return text(QT_TRANSLATE_NOOP("Orla::FileEntry", "Folder"));
    }
    if (kind == "image"_L1) {
        return text(QT_TRANSLATE_NOOP("Orla::FileEntry", "Image"));
    }
    if (kind == "audio"_L1) {
        return text(QT_TRANSLATE_NOOP("Orla::FileEntry", "Audio"));
    }
    if (kind == "video"_L1) {
        return text(QT_TRANSLATE_NOOP("Orla::FileEntry", "Video"));
    }
    if (mimeType == "text/plain"_L1) {
        return text(QT_TRANSLATE_NOOP("Orla::FileEntry", "Text document"));
    }
    const QMimeType type = QMimeDatabase().mimeTypeForName(mimeType);
    if (!type.isValid() || type.isDefault()) {
        return text(QT_TRANSLATE_NOOP("Orla::FileEntry", "File"));
    }
    // The system has the names of the others, in the language of the person.
    QString name = type.comment();
    if (!name.isEmpty()) {
        name[0] = name.at(0).toUpper();
    }
    return name;
}

bool isSameFile(const QString &one, const QString &other)
{
    QT_STATBUF first;
    QT_STATBUF second;
    return QT_LSTAT(QFile::encodeName(one).constData(), &first) == 0 &&
           QT_LSTAT(QFile::encodeName(other).constData(), &second) == 0 && first.st_dev == second.st_dev &&
           first.st_ino == second.st_ino;
}

FileEntry fileEntry(const QFileInfo &info)
{
    if (!info.exists() && !info.isSymLink()) {
        return {};
    }
    const QString path = QDir::cleanPath(info.absoluteFilePath());
    FileEntry entry{.url = QUrl::fromLocalFile(path),
                    .name = info.fileName(),
                    .path = path,
                    .modified = info.lastModified(),
                    .hidden = info.isHidden(),
                    .link = info.isSymLink(),
                    .broken = !info.exists(),
                    .writable = info.isWritable()};
    if (info.isDir()) {
        setFolder(entry);
        return entry;
    }
    entry.size = info.size();
    if (const KService::Ptr application = installedApplication(path)) {
        entry.kind = u"application"_s;
        entry.typeName = text(QT_TRANSLATE_NOOP("Orla::FileEntry", "Shortcut"));
        entry.application = application->storageId();
        entry.icon = application->icon();
        entry.name.chop(desktopSuffix.size());
        return entry;
    }
    setType(entry);
    return entry;
}

FileEntry fileEntry(const KFileItem &item)
{
    if (item.isLocalFile()) {
        FileEntry entry = fileEntry(QFileInfo(item.localPath()));
        if (!entry.name.isEmpty() || !item.name().contains(QChar::ReplacementCharacter)) {
            return entry;
        }
        // Its name was written in another way, by an old disc or by another system. Neither Qt nor KIO finds it by what
        // is left of that name, but the person has to know that it is there.
        entry = {.url = item.url(),
                 .name = item.name(),
                 .modified = item.time(KFileItem::ModificationTime),
                 .hidden = item.isHidden()};
        if (item.isDir()) {
            setFolder(entry);
        } else {
            entry.size = static_cast<qint64>(item.size());
            setType(entry);
        }
        entry.typeName = text(QT_TRANSLATE_NOOP("Orla::FileEntry", "Name that cannot be read"));
        return entry;
    }
    // In the trash.
    FileEntry entry{.url = item.url(),
                    .name = item.text(),
                    .path = item.entry().stringValue(KIO::UDSEntry::UDS_EXTRA),
                    .modified = item.time(KFileItem::ModificationTime),
                    .hidden = item.isHidden(),
                    .link = item.isLink(),
                    .writable = item.isWritable()};
    if (item.isDir()) {
        setFolder(entry);
        return entry;
    }
    entry.size = static_cast<qint64>(item.size());
    setType(entry);
    return entry;
}
} // namespace Orla
