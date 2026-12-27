#pragma once

#include <QString>

namespace Orla
{
// A picture of the person as a wallpaper. It is a copy that Orla made (src/files/own_wallpapers.h), and the preferences
// only have its name, such as "own-0123456789abcdef": no other file can ever be opened because of them.
[[nodiscard]] bool isOwnWallpaper(const QString &id);
// A name that no other one has.
[[nodiscard]] QString newOwnWallpaper();
[[nodiscard]] QString ownWallpaperFolder();
// Where it is or would be, also when nothing is there.
[[nodiscard]] QString ownWallpaperFile(const QString &id);
} // namespace Orla
