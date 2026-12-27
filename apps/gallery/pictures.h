#pragma once

#include "favorites.h"
#include "folder_search.h"

#include <QObject>
#include <QtQmlIntegration/qqmlintegration.h>

class QJSEngine;
class QQmlEngine;

namespace Orla
{
// The pictures of the person, the ones that come with Orla, and which of them are favorite. The windows see them
// through PictureList.
class Pictures : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    // How many there are in each album.
    Q_PROPERTY(int all READ countAll NOTIFY changed)
    Q_PROPERTY(int favorites READ countFavorites NOTIFY changed)
    Q_PROPERTY(int own READ countOwn NOTIFY changed)
    // What the gallery can open, for the window that chooses files.
    Q_PROPERTY(QStringList types READ types CONSTANT)
    // Those of Orla, which the interface names.
    Q_PROPERTY(QList<Orla::FileEntry> wallpapers READ wallpapers WRITE setWallpapers NOTIFY changed)
    // The first search is not over.
    Q_PROPERTY(bool loading READ isLoading NOTIFY changed)
    // There may be more than the ones that are shown.
    Q_PROPERTY(bool cut READ isCut NOTIFY changed)
    // Another number after each change of the marks, for a binding that asks for one of them.
    Q_PROPERTY(int marks READ markRound NOTIFY changed)

public:
    // "file" is where the marks are.
    explicit Pictures(const QString &file, QObject *parent = nullptr);
    static Pictures *create(QQmlEngine *engine, QJSEngine *);

    [[nodiscard]] int countAll() const
    {
        return static_cast<int>(m_own.size() + m_wallpapers.size());
    }
    [[nodiscard]] int countFavorites() const
    {
        return static_cast<int>(favorites().size());
    }
    [[nodiscard]] int countOwn() const
    {
        return static_cast<int>(m_own.size());
    }
    [[nodiscard]] static QStringList types();
    [[nodiscard]] QList<FileEntry> own() const
    {
        return m_own.values();
    }
    [[nodiscard]] QList<FileEntry> favorites() const;
    [[nodiscard]] const QList<FileEntry> &wallpapers() const
    {
        return m_wallpapers;
    }
    void setWallpapers(const QList<FileEntry> &wallpapers);
    [[nodiscard]] bool isLoading() const
    {
        return m_isLoading;
    }
    [[nodiscard]] bool isCut() const
    {
        return m_isCut;
    }
    [[nodiscard]] int markRound() const
    {
        return m_markRound;
    }

    // Where the pictures of the person are, or empty for who has no folder for them.
    [[nodiscard]] static QString usualFolder();
    // The same, for what is brought into it. It is made when it is not there yet.
    Q_INVOKABLE [[nodiscard]] static QUrl folderForNew();

    Q_INVOKABLE [[nodiscard]] bool isFavorite(const QUrl &picture) const
    {
        return m_favorites.contains(picture);
    }
    Q_INVOKABLE void setFavorite(const QUrl &picture, bool favorite);
    // It is on its way to the trash. When it does not get there, look() brings it back.
    Q_INVOKABLE void leave(const QUrl &picture);
    Q_INVOKABLE void look();
    // One of the person, in the folder where they all are.
    Q_INVOKABLE [[nodiscard]] static bool isHere(const QUrl &file);
    // The ones of these that are still there.
    Q_INVOKABLE [[nodiscard]] static QList<QUrl> found(const QList<QUrl> &files);
    // The ones of these that the gallery can open.
    Q_INVOKABLE [[nodiscard]] static QList<QUrl> among(const QList<QUrl> &files);
    // One that moves. It is only looked at when that may be.
    Q_INVOKABLE [[nodiscard]] static bool moves(const QUrl &picture);

Q_SIGNALS:
    void changed();
    void markFailed();

private:
    void add(const QList<FileEntry> &pictures);
    void take(const QList<FileEntry> &pictures, bool isCut);
    void follow();

    FolderSearch m_search;
    Favorites m_favorites;
    QHash<QUrl, FileEntry> m_own;
    QList<FileEntry> m_marked; // Those of the person.
    QList<FileEntry> m_wallpapers;
    QSet<QUrl> m_leaving;
    int m_round = 0;
    int m_markRound = 0;
    bool m_isLoading = true;
    bool m_isCut = false;
};
} // namespace Orla
