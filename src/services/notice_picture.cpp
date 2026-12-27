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
// Pixels. To read more than these takes longer than a part of a frame.
constexpr qint64 quickToRead = 512LL * 512;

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
    // But a copy takes whole rows.
    if (const qsizetype whole = qsizetype{row} * height; bytes.size() < whole) {
        bytes.resize(whole, '\0');
    }
    const QImage picture(reinterpret_cast<const uchar *>(bytes.constData()), width, height, row,
                         transparent ? QImage::Format_RGBA8888 : QImage::Format_RGB888);
    // Its own bytes, because the ones above go away.
    return reduced(picture).copy();
}

// Not valid for a file that is not a picture, or is too large to be one of a notice.
QSize sizeOf(QImageReader &reader, const QString &path)
{
    const QFileInfo file(path);
    // Only a real file: to read a pipe or a device could never end.
    if (!file.isAbsolute() || !file.isFile() || file.size() > largestFile) {
        return {};
    }
    reader.setFileName(path);
    const QSize size = reader.size();
    return size.width() > 2 * largestSide || size.height() > 2 * largestSide ? QSize() : size;
}

NoticePicture fromFile(const QString &text)
{
    const QUrl url(text);
    const QString path = url.isLocalFile() ? url.toLocalFile() : text;
    QImageReader reader;
    const QSize size = sizeOf(reader, path);
    if (size.isValid() && qint64{size.width()} * size.height() > quickToRead) {
        return {.file = path};
    }
    return {.image = size.isValid() ? noticePictureFrom(path) : QImage()};
}
} // namespace

QImage noticePictureFrom(const QString &path)
{
    QImageReader reader;
    const QSize size = sizeOf(reader, path);
    if (!size.isValid()) {
        return {};
    }
    if (size.width() > side || size.height() > side) {
        reader.setScaledSize(size.scaled(side, side, Qt::KeepAspectRatio).expandedTo(QSize(1, 1)));
    }
    return reader.read();
}

NoticePicture noticePicture(const QVariantMap &hints, const QString &icon)
{
    // The order of the standard. The names with "_" are those of its older versions.
    for (const auto &name : {"image-data"_L1, "image_data"_L1}) {
        if (const QImage picture = fromData(hints.value(name)); !picture.isNull()) {
            return {.image = picture};
        }
    }
    for (const auto &name : {"image-path"_L1, "image_path"_L1}) {
        if (NoticePicture picture = fromFile(hints.value(name).toString());
            !picture.image.isNull() || !picture.file.isEmpty()) {
            return picture;
        }
    }
    const QImage old = fromData(hints.value("icon_data"_L1));
    return old.isNull() ? fromFile(icon) : NoticePicture{.image = old};
}
} // namespace Orla
