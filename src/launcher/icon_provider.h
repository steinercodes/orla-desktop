#pragma once

#include <QQuickImageProvider>

namespace Orla
{
// The icons of installed applications: image://application/NAME, where the name is one of the icon theme or a path. An
// application without an icon gives an empty image, and the shell draws a symbol in its place.
class IconProvider : public QQuickImageProvider
{
public:
    IconProvider();

    // After applications came or went. Qt only looks once for the folders of the icons and for what is in them, and the
    // first Flatpak brings a folder that was not there.
    static void lookAgain();

    QPixmap requestPixmap(const QString &id, QSize *size, const QSize &requestedSize) override;
};
} // namespace Orla
