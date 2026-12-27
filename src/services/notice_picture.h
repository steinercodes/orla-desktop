#pragma once

#include <QImage>
#include <QVariantMap>

namespace Orla
{
// The picture that a program sends with a notice, small enough for a card, or a null image. Nothing of what the program
// says about it is trusted.
[[nodiscard]] QImage noticePicture(const QVariantMap &hints);
// From a file that the program names.
[[nodiscard]] QImage noticePictureFrom(const QString &path);
} // namespace Orla
