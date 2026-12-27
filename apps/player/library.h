#pragma once

#include "folder_search.h"
#include "track.h"

#include <QAbstractListModel>
#include <QCollator>
#include <QHash>
#include <QSet>
#include <QThreadPool>

#include <cstdint>
#include <vector>

class QJSEngine;
class QQmlEngine;

namespace Orla
{
// The music and the videos of the person: those of the two folders for them, and the ones that somebody opened from
// another place, until the application closes. The music comes first, and then each one by its title.
class Library : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(int count READ count NOTIFY changed)
    Q_PROPERTY(int videos READ countVideos NOTIFY changed)
    // The first search is not over.
    Q_PROPERTY(bool loading READ isLoading NOTIFY changed)
    // What Orla can play, for the window that chooses files.
    Q_PROPERTY(QStringList audioTypes READ audioTypes CONSTANT)

public:
    enum Role : std::uint16_t { Entry = Qt::UserRole, Kind };

    explicit Library(QObject *parent = nullptr);
    static Library *create(QQmlEngine *engine, QJSEngine *);
    ~Library() override;
    Q_DISABLE_COPY_MOVE(Library)

    [[nodiscard]] int rowCount(const QModelIndex &parent = {}) const override;
    [[nodiscard]] QVariant data(const QModelIndex &index, int role) const override;
    [[nodiscard]] QHash<int, QByteArray> roleNames() const override;

    [[nodiscard]] int count() const
    {
        return static_cast<int>(m_rows.size());
    }
    [[nodiscard]] int countVideos() const
    {
        return m_videos;
    }
    [[nodiscard]] bool isLoading() const
    {
        return m_isLoading;
    }
    [[nodiscard]] static QStringList audioTypes()
    {
        return Orla::audioTypes();
    }
    // In the order of the list.
    [[nodiscard]] QList<QUrl> all() const;
    // What is known about one of them. Also of one that has just gone away, only with its name.
    [[nodiscard]] Track find(const QUrl &file) const;

    Q_INVOKABLE [[nodiscard]] int rowOf(const QUrl &file) const;
    Q_INVOKABLE [[nodiscard]] Orla::Track track(int row) const;
    // Files of another place, which stay in the list from now on.
    void welcome(const QList<QUrl> &files);
    // One that nobody could tell before it played.
    void learnLength(const QUrl &file, qint64 length);
    // The ones of these that Orla can play.
    Q_INVOKABLE [[nodiscard]] static QList<QUrl> among(const QList<QUrl> &files);
    // One that already is in the folder where it would be brought to.
    Q_INVOKABLE [[nodiscard]] static bool isHome(const QUrl &file);
    Q_INVOKABLE [[nodiscard]] static bool isVideo(const QUrl &file);
    // Where new ones go. It is made when it is not there yet, and it is empty for who has no folder for them.
    Q_INVOKABLE [[nodiscard]] static QUrl folderForNew(bool videos);

Q_SIGNALS:
    void changed();
    // What is known about it is another thing now.
    void trackChanged(const QUrl &file);
    void stopped();

private:
    struct Row {
        Track track;
        QCollatorSortKey key;
    };
    // The files of one of the folders, or the guests.
    struct Source {
        QSet<QUrl> files{};
        bool isKnown = false; // All of them were found at least once.
    };

    void take(Source &source, const QList<FileEntry> &files, bool isAll);
    void read(const QList<FileEntry> &files);
    void put(const QList<Track> &tracks);
    void removeAll(const QSet<QUrl> &files);
    [[nodiscard]] bool isWanted(const QUrl &file) const;
    [[nodiscard]] Row rowFor(const Track &track) const;
    [[nodiscard]] static bool isBefore(const Row &one, const Row &other);
    void insertRow(const Track &track);
    void removeRow(int row);
    // After all of the changes that come together.
    void finish();

    QCollator m_collator;
    FolderSearch m_music;
    FolderSearch m_films;
    Source m_ofMusic;
    Source m_ofFilms;
    Source m_guests;
    std::vector<Row> m_rows;
    QHash<QUrl, Track> m_tracks;  // The ones of the list.
    QHash<QUrl, Track> m_awaited; // What is being read, with what its name tells.
    QThreadPool m_reader;
    int m_readings = 0;
    int m_videos = 0;
    bool m_isLoading = true;
};
} // namespace Orla
