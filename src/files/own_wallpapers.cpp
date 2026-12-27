#include "own_wallpapers.h"

#include "own_wallpaper.h"
#include "picture_file.h"
#include "stored_values.h"

#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QGuiApplication>
#include <QImageWriter>
#include <QPainter>
#include <QSaveFile>
#include <QScreen>
#include <QtConcurrentRun>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
constexpr QSize leastSize{2560, 1600};
constexpr int mostSide = 8192; // Not every graphics card takes a larger one.
constexpr int quality = 94;
constexpr qint64 patience = 60; // Seconds.

QImage flat(const QImage &picture, const QColor &ground)
{
    if (!picture.hasAlphaChannel()) {
        return picture;
    }
    QImage result(picture.size(), QImage::Format_RGB32);
    result.fill(ground);
    QPainter(&result).drawImage(0, 0, picture);
    return result;
}

// The name of the copy, or empty.
QString makeCopy(const QString &path, QSize place, const QColor &ground)
{
    QImage picture = readPicture(path, place, PictureFit::Covering);
    if (picture.isNull()) {
        return {};
    }
    if (picture.width() > mostSide || picture.height() > mostSide) {
        picture = picture.scaled(mostSide, mostSide, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    }
    picture = flat(picture, ground);
    // Nothing that was written in the picture goes with it, such as where it was taken.
    const QStringList texts = picture.textKeys();
    for (const QString &one : texts) {
        picture.setText(one, {});
    }
    const QString folder = ownWallpaperFolder();
    if (!QDir().mkpath(folder)) {
        return {};
    }
    QFile::setPermissions(folder, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
    QString id = newOwnWallpaper();
    QSaveFile output(ownWallpaperFile(id));
    if (!output.open(QIODevice::WriteOnly)) {
        return {};
    }
    output.setPermissions(QFile::ReadOwner | QFile::WriteOwner);
    QImageWriter writer(&output, "jpg");
    writer.setQuality(quality);
    return writer.write(picture) && output.commit() ? id : QString();
}
} // namespace

QSize OwnWallpapers::neededSize()
{
    QSize result = leastSize;
    const QList<QScreen *> screens = QGuiApplication::screens();
    for (const QScreen *screen : screens) {
        result = result.expandedTo((QSizeF(screen->size()) * screen->devicePixelRatio()).toSize());
    }
    return result;
}

bool OwnWallpapers::takes(const QUrl &picture)
{
    return picture.isLocalFile() && isPictureName(picture.fileName());
}

void OwnWallpapers::make(const QUrl &picture, const QColor &ground)
{
    QtConcurrent::run(makeCopy, picture.toLocalFile(), neededSize(), ground)
        .then(this, [this, round = ++m_round](const QString &id) {
            if (round != m_round) {
                return;
            }
            if (id.isEmpty()) {
                Q_EMIT failed();
            } else {
                Q_EMIT made(id);
            }
        });
}

void OwnWallpapers::keepOnly(const QStringList &used)
{
    if (usesDefaultPreferences()) {
        return; // It does not know which ones the person uses.
    }
    const QFileInfoList copies = QDir(ownWallpaperFolder()).entryInfoList({u"own-*.jpg"_s}, QDir::Files);
    const QDateTime now = QDateTime::currentDateTime();
    for (const QFileInfo &one : copies) {
        const QString id = one.completeBaseName();
        // One of a clock that was changed is not from the future for ever.
        if (isOwnWallpaper(id) && !used.contains(id) && qAbs(one.lastModified().secsTo(now)) > patience) {
            QFile::remove(one.filePath());
        }
    }
}
} // namespace Orla
