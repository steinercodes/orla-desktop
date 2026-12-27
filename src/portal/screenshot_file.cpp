#include "screenshot_file.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>

#include <limits>

using namespace Qt::StringLiterals;

namespace Orla
{
QImage imageOfCapture(const QVariantMap &description, const QByteArray &pixels)
{
    constexpr qint64 largest = std::numeric_limits<int>::max();
    const qint64 width = description.value(u"width"_s).toUInt();
    const qint64 height = description.value(u"height"_s).toUInt();
    const qint64 stride = description.value(u"stride"_s).toUInt();
    const uint format = description.value(u"format"_s).toUInt();
    if (width == 0 || height == 0 || width > largest / 4 || height > largest || format == QImage::Format_Invalid ||
        format >= QImage::NImageFormats) {
        return {};
    }
    const auto imageFormat = static_cast<QImage::Format>(format);
    if (stride * 8 < width * QImage::toPixelFormat(imageFormat).bitsPerPixel() || stride * height != pixels.size()) {
        return {};
    }
    // The image only borrows the pixels, so it is copied before they go away.
    return QImage(reinterpret_cast<const uchar *>(pixels.constData()), static_cast<int>(width),
                  static_cast<int>(height), stride, imageFormat)
        .copy();
}

QString saveScreenshot(const QImage &image, const QString &folder, const QDateTime &time)
{
    constexpr int attempts = 100;
    const QString name =
        QCoreApplication::translate("ScreenshotFile", "Screenshot of %1").arg(time.toString(u"yyyy-MM-dd HH-mm-ss"_s));
    for (int attempt = 1; attempt <= attempts; ++attempt) {
        const QString suffix = attempt == 1 ? QString() : u" (%1)"_s.arg(attempt);
        QFile file(QDir(folder).filePath(name + suffix + ".png"_L1));
        if (file.open(QIODevice::WriteOnly | QIODevice::NewOnly)) {
            if (image.save(&file, "PNG") && file.flush()) {
                return file.fileName();
            }
            file.remove();
            return {};
        }
        if (!file.exists()) {
            return {};
        }
    }
    return {};
}
} // namespace Orla
