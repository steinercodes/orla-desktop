#include "notice_picture.h"

#include <QDBusArgument>
#include <QFileInfo>
#include <QImageReader>
#include <QUrl>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
constexpr int side = 128; // Three times the size on the screen, for a monitor with a large scale.
constexpr int largestSide = 4096;
constexpr qint64 largestFile = 16LL * 1024 * 1024;

QImage reduced(const QImage &picture)
{
    return picture.width() <= side && picture.height() <= side
               ? picture
               : picture.scaled(side, side, Qt::KeepAspectRatio, Qt::SmoothTransformation);
}

// (iiibiiay): width, height, bytes in a row, transparency, bits of each color, colors and the bytes.
QImage fromData(const QVariant &value)
{
    const auto argument = value.value<QDBusArgument>();
    if (argument.currentType() != QDBusArgument::StructureType || argument.currentSignature() != "(iiibiiay)"_L1) {
        return {};
    }
    int width = 0;
    int height = 0;
    int row = 0;
    bool transparent = false;
    int bits = 0;
    int colors = 0;
    QByteArray bytes;
    argument.beginStructure();
    argument >> width >> height >> row >> transparent >> bits >> colors >> bytes;
    argument.endStructure();
    const int pixel = transparent ? 4 : 3;
    if (width < 1 || height < 1 || width > largestSide || height > largestSide || bits != 8 || colors != pixel ||
        row < width * pixel ||
        row > 2 * largestSide * pixel
        // The last row may end with its last pixel.
        || bytes.size() < static_cast<qint64>(row) * (height - 1) + static_cast<qint64>(width) * pixel) {
        return {};
    }
    const QImage picture(reinterpret_cast<const uchar *>(bytes.constData()), width, height, row,
                         transparent ? QImage::Format_RGBA8888 : QImage::Format_RGB888);
    // Its own bytes, because the ones above go away.
    return reduced(picture).copy();
}
} // namespace

QImage noticePictureFrom(const QString &path)
{
    const QFileInfo file(path);
    // Only a real file: to read a pipe or a device could never end.
    if (!file.isAbsolute() || !file.isFile() || file.size() > largestFile) {
        return {};
    }
    QImageReader reader(path);
    const QSize size = reader.size();
    if (!size.isValid() || size.width() > 2 * largestSide || size.height() > 2 * largestSide) {
        return {};
    }
    if (size.width() > side || size.height() > side) {
        reader.setScaledSize(size.scaled(side, side, Qt::KeepAspectRatio).expandedTo(QSize(1, 1)));
    }
    return reader.read();
}

QImage noticePicture(const QVariantMap &hints)
{
    // The order of the standard. The names with "_" are those of its older versions.
    for (const auto &name : {"image-data"_L1, "image_data"_L1}) {
        if (const QImage picture = fromData(hints.value(name)); !picture.isNull()) {
            return picture;
        }
    }
    for (const auto &name : {"image-path"_L1, "image_path"_L1}) {
        const QString path = hints.value(name).toString();
        const QUrl url(path);
        if (const QImage picture = noticePictureFrom(url.isLocalFile() ? url.toLocalFile() : path); !picture.isNull()) {
            return picture;
        }
    }
    return fromData(hints.value("icon_data"_L1));
}
} // namespace Orla
