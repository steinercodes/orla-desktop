#include "thumbnails.h"

#include "picture_answer.h"
#include "picture_file.h"

#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QImageWriter>
#include <QSaveFile>
#include <QStandardPaths>
#include <QThread>
#include <QUrl>

#include <algorithm>
#include <array>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
struct Size {
    int side;
    QLatin1StringView folder;
};
constexpr std::array sizes{Size{128, "normal"_L1}, Size{256, "large"_L1}, Size{512, "x-large"_L1},
                           Size{1024, "xx-large"_L1}};
const QString noPicture = u"There is no picture of it"_s;

// Of "TIME/PATH", which is what comes after the name of the provider.
QString pathOfPicture(const QString &id)
{
    return QUrl::fromPercentEncoding(id.section(u'/', 1).toUtf8());
}

const QString uriKey = u"Thumb::URI"_s;
const QString timeKey = u"Thumb::MTime"_s;

void store(QImage image, const QString &file, const QString &uri, qint64 time)
{
    const QString folder = QFileInfo(file).path();
    const auto onlyMine = QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner;
    if (!QDir().exists(folder) && (!QDir().mkpath(folder) || !QFile::setPermissions(folder, onlyMine))) {
        return;
    }
    QSaveFile output(file);
    if (!output.open(QIODevice::WriteOnly)) {
        return;
    }
    output.setPermissions(QFile::ReadOwner | QFile::WriteOwner);
    image.setText(uriKey, uri);
    image.setText(timeKey, QString::number(time));
    image.setText(u"Software"_s, u"Orla"_s);
    if (QImageWriter(&output, "png").write(image)) {
        output.commit();
    }
}
} // namespace

QImage thumbnail(const QString &path, int side)
{
    const QFileInfo info(path);
    if (!info.isFile()) {
        return {};
    }
    const auto *const size = std::ranges::find_if(
        sizes, [side](const Size &one) { return one.side >= side || one.side == sizes.back().side; });
    const QString uri = QUrl::fromLocalFile(info.absoluteFilePath()).toString(QUrl::FullyEncoded);
    const qint64 time = info.lastModified().toSecsSinceEpoch();
    const QString cache = QStandardPaths::writableLocation(QStandardPaths::GenericCacheLocation) + "/thumbnails/"_L1;
    const QString file = cache + size->folder + u'/' +
                         QString::fromLatin1(QCryptographicHash::hash(uri.toUtf8(), QCryptographicHash::Md5).toHex()) +
                         ".png"_L1;
    if (const QImage known(file, "png"); known.text(uriKey) == uri && known.text(timeKey) == QString::number(time)) {
        return known;
    }
    const QImage image = readPicture(path, {size->side, size->side});
    // The images of a disc that is only here for a while, or that is encrypted, leave nothing in this one.
    if (!image.isNull() && path.startsWith(QDir::homePath() + u'/') && !path.startsWith(cache)) {
        store(image, file, uri, time);
    }
    return image;
}

ThumbnailProvider::ThumbnailProvider()
{
    // The interface needs the others.
    m_threads.setMaxThreadCount(std::clamp(QThread::idealThreadCount() / 2, 1, 4));
}

QQuickImageResponse *ThumbnailProvider::requestImageResponse(const QString &id, const QSize &requestedSize)
{
    const int side = std::max({requestedSize.width(), requestedSize.height(), 1});
    return answerWith(m_threads, [path = pathOfPicture(id), side] { return thumbnail(path, side); }, noPicture);
}

PictureProvider::PictureProvider()
{
    // Each one may need much memory.
    m_threads.setMaxThreadCount(2);
}

QQuickImageResponse *PictureProvider::requestImageResponse(const QString &id, const QSize &requestedSize)
{
    const QSize place = requestedSize.expandedTo({1, 1}).boundedTo({mostSide, mostSide});
    return answerWith(m_threads, [path = pathOfPicture(id), place] { return readPicture(path, place); }, noPicture);
}
} // namespace Orla
