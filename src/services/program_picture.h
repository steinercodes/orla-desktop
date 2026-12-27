#pragma once

#include <QImage>
#include <QVariantMap>

namespace Orla
{
// The picture of a program in the background, from what it says about itself, or a null image. Nothing of that is
// trusted. Only for the thread of the interface, because of the icon theme.
[[nodiscard]] QImage programPicture(const QVariantMap &known, bool urgent);
// Whether most of what is seen in it is light, so that it needs something dark behind.
[[nodiscard]] bool isBright(const QImage &picture);
} // namespace Orla
