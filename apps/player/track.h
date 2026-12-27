#pragma once

#include "file_entry.h"

#include <QObject>
#include <QString>
#include <QStringList>
#include <QUrl>
#include <QtQmlIntegration/qqmlintegration.h>

namespace Orla
{
// A piece of music or a video, as the list shows it.
struct Track {
    Q_GADGET
    QML_VALUE_TYPE(track)
    Q_PROPERTY(QUrl url MEMBER url)
    Q_PROPERTY(QString title MEMBER title)
    Q_PROPERTY(QString by MEMBER by)
    Q_PROPERTY(qint64 length MEMBER length)
    Q_PROPERTY(bool video MEMBER video)

public:
    QUrl url{};
    QString title{};   // Its own one, or the name of the file without the part that tells the type.
    QString by{};      // Who made it, or empty.
    qint64 length = 0; // Milliseconds, or 0 while nobody knows.
    bool video = false;
    // What tells that the file is still the same.
    QDateTime modified{};
    qint64 size = 0;

    bool operator==(const Track &) const = default;
};

// What Orla takes for music or for a video. Nothing in it is trusted: a list of addresses is none of them, whatever its
// name says, because playing it would look for them in the internet.

// The types that Orla can play, such as "audio/flac".
[[nodiscard]] const QStringList &trackTypes();
[[nodiscard]] QStringList audioTypes();
[[nodiscard]] bool isVideoName(const QString &name);
// Only by its name: nothing is opened.
[[nodiscard]] bool isTrackName(const QString &name);
// By what is in it, for one that is going to be played.
[[nodiscard]] bool isTrack(const QString &path);

// Only with what its name tells.
[[nodiscard]] Track plainTrack(const FileEntry &file);
// With the title, the author and the length that are in it. For any thread, because it reads the file.
[[nodiscard]] Track readTrack(const FileEntry &file);
} // namespace Orla
