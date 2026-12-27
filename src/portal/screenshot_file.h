#pragma once

#include <QByteArray>
#include <QDateTime>
#include <QImage>
#include <QString>
#include <QVariantMap>

namespace Orla
{
// From the pixels that org.kde.KWin.ScreenShot2 sends. Null when they are not what their description says.
[[nodiscard]] QImage imageOfCapture(const QVariantMap &description, const QByteArray &pixels);

// Returns the path of the new file, or nothing when it cannot be written. Never replaces a file.
[[nodiscard]] QString saveScreenshot(const QImage &image, const QString &folder, const QDateTime &time);
} // namespace Orla
