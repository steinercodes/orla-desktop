#pragma once

#include <QImage>
#include <QVariantMap>

namespace Orla
{
// The picture that a program sends with a notice. Nothing of what the program says about it is trusted.
struct NoticePicture {
    QImage image{}; // Small enough for a card, or null.
    QString file{}; // Of one that takes long to read, for noticePictureFrom() outside of the thread of the interface.
};
// "icon" is what the program says besides the hints: a file is also a picture.
[[nodiscard]] NoticePicture noticePicture(const QVariantMap &hints, const QString &icon = {});
// From a file that the program names, or a null image.
[[nodiscard]] QImage noticePictureFrom(const QString &path);
} // namespace Orla
