#pragma once

#include <QImage>
#include <QString>
#include <QStringList>

namespace Orla
{
// What Orla takes for a picture, and how it reads one. Nothing in it is trusted: its content tells what it is, whatever
// its name says, only the reader of that format runs, and the size of the file, of the picture and of the memory have
// limits. Other readers that are installed start programs, or nobody looks after them.

// The types that this computer can read, such as "image/jpeg".
[[nodiscard]] const QStringList &pictureTypes();
// Only by its name: nothing is opened.
[[nodiscard]] bool isPictureName(const QString &name);
// The reader for what is in it, such as "jpeg", or empty when it is none of them.
[[nodiscard]] QByteArray pictureFormat(const QString &path);

enum class PictureFit : quint8 {
    Inside,  // All of it fits there.
    Covering // It fills all of the place, and leaves it on one of the sides.
};
// As its camera was held. It is never made larger than it is, except for a drawing, which has no pixels. Null for
// what cannot be read. For any thread.
[[nodiscard]] QImage readPicture(const QString &path, QSize place, PictureFit fit = PictureFit::Inside);
} // namespace Orla
