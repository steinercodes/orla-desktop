#pragma once

#include "file_entry.h"

#include <KDirWatch>

#include <QObject>
#include <QStandardPaths>
#include <QTimer>
#include <QUrl>

#include <thread>

namespace Orla
{
// The files of one kind in a folder and in what is inside of it. It looks for them in the background, and again when
// something changes there. Nothing hidden, because programs keep theirs like that, and no folder behind a link.
class FolderSearch : public QObject
{
    Q_OBJECT

public:
    static constexpr int most = 50000; // Files.
    static constexpr int allFolders = -1;

    // By the name of a file, for a thread that is not the one of the interface.
    using Kind = bool (*)(const QString &name);

    explicit FolderSearch(Kind isWanted, QObject *parent = nullptr);

    // "depth" is how many folders down it goes. An empty path stops it.
    void setFolder(const QString &folder, int depth);
    [[nodiscard]] const QString &folder() const
    {
        return m_folder;
    }
    // One of the folders of a person, or empty for who does not have it: the home is in its place then, and it has
    // files that nobody wants to see.
    [[nodiscard]] static QString ownFolder(QStandardPaths::StandardLocation location);
    // The same, for what is brought into it. It is made when it is not there yet.
    [[nodiscard]] static QUrl madeFolder(QStandardPaths::StandardLocation location);
    // Now, without waiting for a change to be noticed.
    void look();

Q_SIGNALS:
    // Some of them, while there are more to come.
    void foundSome(const QList<FileEntry> &files);
    // All of them. "isCut" when there may be more than the ones that fit.
    void found(const QList<FileEntry> &files, bool isCut);

private:
    void watch(const QStringList &folders);

    Kind m_isWanted;
    QString m_folder;
    int m_depth = 0;
    int m_round = 0; // What another one still sends does not count.
    KDirWatch m_watch;
    QStringList m_watched;
    QTimer m_pause; // Many changes come together.
    std::jthread m_work;
};
} // namespace Orla
