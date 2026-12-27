#pragma once

#include <QDateTime>
#include <QObject>
#include <QString>
#include <QUrl>
#include <QtQmlIntegration/qqmlintegration.h>

class KFileItem;
class QFileInfo;

namespace Orla
{
// A file or a folder, as a list shows it.
struct FileEntry {
    Q_GADGET
    QML_VALUE_TYPE(fileEntry)
    // Also from { url: …, name: … }, for what has no file.
    QML_STRUCTURED_VALUE
    Q_PROPERTY(QUrl url MEMBER url)
    Q_PROPERTY(QString name MEMBER name)
    Q_PROPERTY(QString kind MEMBER kind)
    Q_PROPERTY(QString typeName MEMBER typeName)
    Q_PROPERTY(QString path MEMBER path)
    Q_PROPERTY(QString application MEMBER application)
    Q_PROPERTY(QString icon MEMBER icon)
    Q_PROPERTY(QDateTime modified MEMBER modified)
    Q_PROPERTY(qint64 size MEMBER size)
    Q_PROPERTY(bool hidden MEMBER hidden)
    Q_PROPERTY(bool link MEMBER link)
    Q_PROPERTY(bool broken MEMBER broken)
    Q_PROPERTY(bool writable MEMBER writable)
    Q_PROPERTY(bool folder READ isFolder)

public:
    QUrl url{};
    QString name{};
    // Those of the design: "folder", "text", "image", "audio", "video" and "application", and "other" for the rest.
    QString kind{};
    QString typeName{};    // "Imagem".
    QString path{};        // On this computer, or empty. Of something in the trash, where it was.
    QString application{}; // For "application": the id of its desktop entry.
    QString icon{};        // For "application": its name in the theme of icons.
    QDateTime modified{};
    qint64 size = 0; // Of a folder, nothing: how many things it has takes a look at it.
    bool hidden = false;
    bool link = false;
    bool broken = false; // A link to what is not there.
    bool writable = false;

    [[nodiscard]] bool isFolder() const
    {
        return kind == QLatin1StringView("folder");
    }
    bool operator==(const FileEntry &) const = default;
};

// The type is the one of its name, because nothing is opened. Without a name when there is nothing there.
[[nodiscard]] FileEntry fileEntry(const QFileInfo &info);
// Also of the trash.
[[nodiscard]] FileEntry fileEntry(const KFileItem &item);

// Both paths lead to the same file: through a link in the way, by another name of it, or with other capital letters on
// a disc that does not see them.
[[nodiscard]] bool isSameFile(const QString &one, const QString &other);

// "folder", "text", and so on, and what a person calls it.
[[nodiscard]] QString kindOfType(const QString &mimeType);
[[nodiscard]] QString nameOfType(const QString &mimeType);
} // namespace Orla
