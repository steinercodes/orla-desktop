#include "own_wallpaper.h"

#include <QRandomGenerator>
#include <QStandardPaths>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
constexpr auto beginning = "own-"_L1;
constexpr int digits = 16;
} // namespace

bool isOwnWallpaper(const QString &id)
{
    return id.size() == beginning.size() + digits && id.startsWith(beginning) &&
           std::ranges::all_of(id.sliced(beginning.size()),
                               [](QChar one) { return (one >= u'0' && one <= u'9') || (one >= u'a' && one <= u'f'); });
}

QString newOwnWallpaper()
{
    return beginning + u"%1"_s.arg(QRandomGenerator::system()->generate64(), digits, 16, u'0');
}

QString ownWallpaperFolder()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + "/orla/wallpapers"_L1;
}

QString ownWallpaperFile(const QString &id)
{
    return ownWallpaperFolder() + u'/' + id + ".jpg"_L1;
}
} // namespace Orla
