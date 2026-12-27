#include "icon_provider.h"

#include <QFileInfo>
#include <QIcon>
#include <QStandardPaths>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
constexpr int usualSize = 64;
}

IconProvider::IconProvider() : QQuickImageProvider(QQuickImageProvider::Pixmap)
{
    // Installed applications bring their own icons to this one. Orla does not follow the icon theme of another desktop.
    QIcon::setThemeName(QStringLiteral("hicolor"));
}

void IconProvider::lookAgain()
{
    QStringList places = QIcon::themeSearchPaths();
    const QStringList now =
        QStandardPaths::locateAll(QStandardPaths::GenericDataLocation, u"icons"_s, QStandardPaths::LocateDirectory);
    for (const QString &place : now) {
        if (!places.contains(place)) {
            places.append(place);
        }
    }
    // Also with the same ones, this forgets what was in them.
    QIcon::setThemeSearchPaths(places);
}

QPixmap IconProvider::requestPixmap(const QString &id, QSize *size, const QSize &requestedSize)
{
    const int side = std::max({requestedSize.width(), requestedSize.height(), 0});
    const QIcon icon = QFileInfo(id).isAbsolute() ? QIcon(id) : QIcon::fromTheme(id);
    // The size already counts the scale of the monitor.
    QPixmap picture = icon.pixmap(QSize(side ? side : usualSize, side ? side : usualSize), 1.0);
    if (picture.isNull()) {
        picture = QPixmap(1, 1);
        picture.fill(Qt::transparent);
    }
    if (size) {
        *size = picture.size();
    }
    return picture;
}
} // namespace Orla
