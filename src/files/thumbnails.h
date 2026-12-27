#pragma once

#include <QImage>
#include <QQuickAsyncImageProvider>
#include <QThreadPool>

namespace Orla
{
// A small picture of an image, as the specification of thumbnails of freedesktop has it: the one that another program
// made, or a new one that others find too. A null image for what is damaged, too large, or not an image. "side" is the
// one of the square where it goes, in the pixels of the monitor. For any thread.
[[nodiscard]] QImage thumbnail(const QString &path, int side);

// image://thumbnail/TIME/PATH, where TIME is when the file changed, so that nobody keeps an old picture.
class ThumbnailProvider : public QQuickAsyncImageProvider
{
public:
    ThumbnailProvider();

    QQuickImageResponse *requestImageResponse(const QString &id, const QSize &requestedSize) override;

private:
    QThreadPool m_threads;
};

// image://picture/TIME/PATH, as large as it is asked for or as it is.
class PictureProvider : public QQuickAsyncImageProvider
{
public:
    // A photograph this large already is a hundred megabytes in the memory.
    static constexpr int mostSide = 6144;

    PictureProvider();

    QQuickImageResponse *requestImageResponse(const QString &id, const QSize &requestedSize) override;

private:
    QThreadPool m_threads;
};
} // namespace Orla
