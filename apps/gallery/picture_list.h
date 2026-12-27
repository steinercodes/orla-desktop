#pragma once

#include "file_list.h"
#include "folder_search.h"
#include "pictures.h"

#include <QPointer>

namespace Orla
{
// One of the albums, the pictures of a folder, or only some that were chosen. What changes there changes here too.
class PictureList : public FileList
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(Orla::Pictures *library READ library WRITE setLibrary NOTIFY libraryChanged REQUIRED)
    // "all", "favorites", "wallpapers" or "own". Empty while something else is shown.
    Q_PROPERTY(QString album READ album WRITE setAlbum NOTIFY sourceChanged)

public:
    explicit PictureList(QObject *parent = nullptr);

    [[nodiscard]] Pictures *library() const
    {
        return m_library;
    }
    void setLibrary(Pictures *library);
    [[nodiscard]] QString album() const
    {
        return m_album;
    }
    void setAlbum(const QString &album);

    // With one picture, all of its folder. With many, only them.
    Q_INVOKABLE void showFiles(const QList<QUrl> &pictures);
    // It goes to the trash: nothing waits for the disc.
    Q_INVOKABLE void leave(const QUrl &picture);
    // After it went, or when it could not go: what is there now is what counts.
    Q_INVOKABLE void look();

Q_SIGNALS:
    void libraryChanged();
    void sourceChanged();

private:
    void follow();
    // Only what is different changes.
    void take(const QList<FileEntry> &pictures);
    // One picture is always the one that is seen, also when the one before it has just gone.
    void drop(const QList<QUrl> &pictures);

    QPointer<Pictures> m_library;
    QString m_album;
    FolderSearch m_search;
    QList<QUrl> m_asked; // They are shown whatever they are called.
    QSet<QUrl> m_leaving;
};
} // namespace Orla
