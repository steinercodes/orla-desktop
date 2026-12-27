#include "sent_pictures.h"

#include <QPainter>
#include <QPainterPath>

namespace Orla
{
namespace
{
constexpr double roundness = .24; // Of the side, as in the icons of design/img.
}

QImage drawSentPicture(const QImage &original, SentPicture kind, int side)
{
    QImage drawn(side, side, QImage::Format_ARGB32_Premultiplied);
    drawn.fill(Qt::transparent);
    if (original.isNull()) {
        return drawn;
    }
    const bool fills = kind == SentPicture::Photo;
    const QImage filling = original.scaled(side, side, fills ? Qt::KeepAspectRatioByExpanding : Qt::KeepAspectRatio,
                                           Qt::SmoothTransformation);
    QPainter painter(&drawn);
    painter.setRenderHint(QPainter::Antialiasing);
    if (fills) {
        QPainterPath frame;
        frame.addRoundedRect(drawn.rect(), roundness * side, roundness * side);
        painter.setClipPath(frame);
    }
    painter.drawImage((side - filling.width()) / 2, (side - filling.height()) / 2, filling);
    return drawn;
}

QImage SentPictures::requestImage(const QString &picture, QSize *size, const QSize &requestedSize)
{
    const QImage original = m_source(picture.section(u'/', 0, 0));
    const int side = requestedSize.width() > 0 ? requestedSize.width() : std::max(original.width(), 1);
    if (size) {
        *size = QSize(side, side);
    }
    return drawSentPicture(original, m_kind, side);
}
} // namespace Orla
