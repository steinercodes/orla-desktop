#pragma once

#include <QColor>
#include <QObject>
#include <QStringList>
#include <QUrl>
#include <QtQmlIntegration/qqmlintegration.h>

namespace Orla
{
// Pictures of the person as wallpapers. The session and its lock never open the picture itself, which nobody checked:
// this makes a copy of it, without anything but its pixels and as large as the monitors need, and the preferences only
// have the name of that copy (src/settings/own_wallpaper.h).
class OwnWallpapers : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    using QObject::QObject;

    // Whether this can be one, by its name.
    Q_INVOKABLE [[nodiscard]] static bool takes(const QUrl &picture);
    // In the background, and then made() or failed(). "ground" is what is seen behind a picture with transparent parts.
    Q_INVOKABLE void make(const QUrl &picture, const QColor &ground);
    // The others are erased, but not one that has just been made: somebody is about to use it.
    Q_INVOKABLE static void keepOnly(const QStringList &used);

    // How large a copy is, so that it fills any of the monitors. For the tests.
    [[nodiscard]] static QSize neededSize();

Q_SIGNALS:
    void made(const QString &id);
    void failed();

private:
    int m_round = 0; // Only the last one that was asked for counts.
};
} // namespace Orla
