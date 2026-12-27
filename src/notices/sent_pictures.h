#pragma once

#include <QImage>
#include <QQuickImageProvider>

#include <functional>

namespace Orla
{
// A photo fills all of the square, with the round corners of the icons of the applications. An icon has its own shape.
enum class SentPicture : quint8 { Photo, Icon };

// What another program sent, drawn for a square of this side. Transparent without a picture.
[[nodiscard]] QImage drawSentPicture(const QImage &original, SentPicture kind, int side);

// The pictures that other programs send, with a notice or while they are in the background: image://notice/PICTURE,
// with Notice::picture, and image://program/PICTURE, with BackgroundProgram::picture. For the shell, which has them.
class SentPictures : public QQuickImageProvider
{
public:
    using Source = std::function<QImage(const QString &id)>;

    SentPictures(SentPicture kind, Source source)
        : QQuickImageProvider(QQuickImageProvider::Image), m_kind(kind), m_source(std::move(source))
    {
    }

    QImage requestImage(const QString &picture, QSize *size, const QSize &requestedSize) override;

private:
    SentPicture m_kind;
    Source m_source;
};
} // namespace Orla
