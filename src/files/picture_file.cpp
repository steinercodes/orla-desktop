#include "picture_file.h"

#include <QFile>
#include <QFileInfo>
#include <QImageReader>
#include <QMimeDatabase>
#include <QSet>

#include <algorithm>
#include <array>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
// Larger ones are not looked at. A photograph has some tens of megabytes at the most.
constexpr qint64 mostBytes = qint64{256} * 1024 * 1024;
constexpr qint64 mostPixels = qint64{160} * 1000 * 1000;
constexpr int mostMegabytes = 1024; // Of memory for one picture.

struct Format {
    QLatin1StringView type;
    QLatin1StringView reader;
};
constexpr std::array formats{
    Format{"image/jpeg"_L1, "jpeg"_L1},
    Format{"image/png"_L1, "png"_L1},
    Format{"image/apng"_L1, "png"_L1},
    Format{"image/gif"_L1, "gif"_L1},
    Format{"image/webp"_L1, "webp"_L1},
    Format{"image/svg+xml"_L1, "svg"_L1},
    Format{"image/svg+xml-compressed"_L1, "svgz"_L1},
    Format{"image/bmp"_L1, "bmp"_L1},
    Format{"image/avif"_L1, "avif"_L1},
    Format{"image/heif"_L1, "heif"_L1},
    Format{"image/jxl"_L1, "jxl"_L1},
    Format{"image/tiff"_L1, "tiff"_L1},
    Format{"image/vnd.microsoft.icon"_L1, "ico"_L1},
};

QByteArray readerOf(const QString &type)
{
    const auto *const found = std::ranges::find(formats, type, &Format::type);
    return found == formats.end() || !pictureTypes().contains(type) ? QByteArray() : QByteArray(found->reader.data());
}

QByteArray formatOf(QFile &file)
{
    const QMimeDatabase types;
    const QMimeType content = types.mimeTypeForData(&file);
    if (const QByteArray reader = readerOf(content.name()); !reader.isEmpty()) {
        return reader;
    }
    // A drawing is a text, and only its name may tell it from the others.
    const QString named = types.mimeTypeForFile(file.fileName(), QMimeDatabase::MatchExtension).name();
    const bool isDrawing = (named == "image/svg+xml"_L1 && content.inherits(u"text/plain"_s)) ||
                           (named == "image/svg+xml-compressed"_L1 && content.inherits(u"application/gzip"_s));
    return isDrawing ? readerOf(named) : QByteArray();
}
} // namespace

const QStringList &pictureTypes()
{
    static const QStringList all = [] {
        const QList<QByteArray> known = QImageReader::supportedImageFormats();
        QStringList result;
        for (const Format &one : formats) {
            if (known.contains(QByteArray(one.reader.data()))) {
                result.append(one.type);
            }
        }
        return result;
    }();
    return all;
}

bool isPictureName(const QString &name)
{
    static const QSet<QString> suffixes = [] {
        const QMimeDatabase types;
        QSet<QString> result;
        for (const QString &type : pictureTypes()) {
            const QStringList some = types.mimeTypeForName(type).suffixes();
            result.unite(QSet<QString>(some.begin(), some.end()));
        }
        return result;
    }();
    const qsizetype dot = name.lastIndexOf(u'.');
    return dot > 0 && suffixes.contains(name.sliced(dot + 1).toLower());
}

QByteArray pictureFormat(const QString &path)
{
    QFile file(path);
    return QFileInfo(path).isFile() && file.open(QIODevice::ReadOnly) ? formatOf(file) : QByteArray();
}

QImage readPicture(const QString &path, QSize place, PictureFit fit)
{
    QFile file(path);
    // Nothing that has no end, such as a pipe.
    if (!QFileInfo(path).isFile() || !file.open(QIODevice::ReadOnly) || file.size() == 0 || file.size() > mostBytes) {
        return {};
    }
    const QByteArray format = formatOf(file);
    if (format.isEmpty()) {
        return {};
    }
    QImageReader reader(&file, format);
    QImageReader::setAllocationLimit(mostMegabytes);
    reader.setAutoDetectImageFormat(false);
    reader.setAutoTransform(true);

    const bool isDrawing = format.startsWith("svg");
    const auto way = fit == PictureFit::Inside ? Qt::KeepAspectRatio : Qt::KeepAspectRatioByExpanding;
    // The place is for the picture as it is seen, and the reader counts before it turns it.
    const bool isTurned = reader.transformation().testFlag(QImageIOHandler::TransformationRotate90);
    const QSize seen = isTurned ? place.transposed() : place;
    if (const QSize whole = reader.size(); whole.isValid()) {
        if (qint64{whole.width()} * whole.height() > mostPixels) {
            return {};
        }
        const QSize wanted = whole.scaled(seen, way).expandedTo({1, 1});
        if (isDrawing || wanted.width() < whole.width()) {
            reader.setScaledSize(wanted);
        }
    }
    const QImage image = reader.read();
    if (image.isNull()) {
        return {};
    }
    // Not every reader makes it smaller, nor tells the size before.
    const QSize wanted = image.size().scaled(place, way).expandedTo({1, 1});
    return wanted.width() < image.width() ? image.scaled(wanted, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
                                          : image;
}
} // namespace Orla
