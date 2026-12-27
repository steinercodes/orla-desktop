#include "program_picture.h"

#include "notice_picture.h"

#include <QDBusArgument>
#include <QDeadlineTimer>
#include <QDirIterator>
#include <QFileInfo>
#include <QIcon>
#include <QtEndian>

using namespace Qt::StringLiterals;
using namespace std::chrono_literals;

namespace Orla
{
namespace
{
constexpr int side = 64; // Twice the size on the screen.
constexpr int largestSide = 1024;
constexpr int mostPictures = 16;
constexpr int mostFiles = 2000;
constexpr auto longestSearch = 200ms; // The shell waits for it.
constexpr qsizetype longestName = 200;

QImage reduced(const QImage &picture)
{
    return picture.width() <= side && picture.height() <= side
               ? picture
               : picture.scaled(side, side, Qt::KeepAspectRatio, Qt::SmoothTransformation);
}

// a(iiay): the same picture in some sizes, with the bytes of each pixel as ARGB from the first to the last.
QImage fromPixels(const QVariant &value)
{
    const auto argument = value.value<QDBusArgument>();
    if (argument.currentSignature() != "a(iiay)"_L1) {
        return {};
    }
    QImage best;
    argument.beginArray();
    for (int count = 0; !argument.atEnd() && count < mostPictures; ++count) {
        int width = 0;
        int height = 0;
        QByteArray bytes;
        argument.beginStructure();
        argument >> width >> height >> bytes;
        argument.endStructure();
        if (width < 1 || height < 1 || width > largestSide || height > largestSide ||
            bytes.size() != qsizetype{4} * width * height) {
            continue;
        }
        // The smallest one that is large enough, or else the largest one.
        const bool isBetter =
            best.isNull() || (best.width() < side ? width > best.width() : width >= side && width < best.width());
        if (isBetter) {
            QImage picture(width, height, QImage::Format_ARGB32);
            for (int row = 0; row < height; ++row) {
                qFromBigEndian<quint32>(bytes.constData() + qsizetype{4} * width * row, width, picture.scanLine(row));
            }
            best = picture;
        }
    }
    argument.endArray(); // Without it, the message is never released.
    return reduced(best);
}

// From the folder that the program brings, which may be a whole icon theme or only have the files.
QImage fromFolder(const QString &folder, const QString &name)
{
    if (!QFileInfo(folder).isAbsolute()) {
        return {};
    }
    QString best;
    qint64 size = -1;
    // Everything that is there counts, and not only what has this name: the folder may be the whole computer.
    QDirIterator files(folder, QDir::AllEntries | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
    const QDeadlineTimer patience(longestSearch);
    for (int count = 0; files.hasNext() && count < mostFiles && !patience.hasExpired(); ++count) {
        const QFileInfo file = files.nextFileInfo();
        if (file.completeBaseName() != name || !file.isFile() ||
            (file.suffix() != "svg"_L1 && file.suffix() != "png"_L1)) {
            continue;
        }
        // A drawing is good in any size, and a larger file has more pixels.
        const qint64 worth = file.suffix() == "svg"_L1 ? std::numeric_limits<qint64>::max() : file.size();
        if (worth > size) {
            size = worth;
            best = file.filePath();
        }
    }
    return best.isEmpty() ? QImage() : reduced(noticePictureFrom(best));
}

QImage fromName(const QString &name, const QString &folder)
{
    if (name.isEmpty() || name.size() > longestName) {
        return {};
    }
    if (QFileInfo(name).isAbsolute()) {
        return reduced(noticePictureFrom(name));
    }
    if (name.contains(u'/') || name.contains(u'*') || name.contains(u'?') || name.contains(u'[')) {
        return {}; // Not a name, but a way to somewhere else.
    }
    if (const QImage own = fromFolder(folder, name); !own.isNull()) {
        return own;
    }
    return QIcon::fromTheme(name).pixmap(QSize(side, side), 1.0).toImage();
}
} // namespace

QImage programPicture(const QVariantMap &known, bool urgent)
{
    const auto text = [&known](const QString &name) { return known.value(name).toString(); };
    const QString folder = text(u"IconThemePath"_s);
    for (const QString &kind : urgent ? QStringList{u"AttentionIcon"_s, u"Icon"_s} : QStringList{u"Icon"_s}) {
        if (const QImage picture = fromName(text(kind + "Name"_L1), folder); !picture.isNull()) {
            return picture;
        }
        if (const QImage picture = fromPixels(known.value(kind + "Pixmap"_L1)); !picture.isNull()) {
            return picture;
        }
    }
    return {};
}

bool isBright(const QImage &picture)
{
    const QImage small =
        picture.scaled(16, 16, Qt::KeepAspectRatio, Qt::SmoothTransformation).convertToFormat(QImage::Format_ARGB32);
    double light = 0;
    double seen = 0;
    for (int y = 0; y < small.height(); ++y) {
        for (int x = 0; x < small.width(); ++x) {
            const QRgb pixel = small.pixel(x, y);
            light += qGray(pixel) * qAlpha(pixel);
            seen += qAlpha(pixel);
        }
    }
    constexpr double most = 200; // Of 255.
    return seen > 0 && light / seen > most;
}
} // namespace Orla
