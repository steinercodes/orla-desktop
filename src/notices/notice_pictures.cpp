#include "notice_pictures.h"

#include "notice_book.h"
#include "picture_answer.h"
#include "sent_pictures.h"

#include <QBuffer>
#include <QDBusMessage>
#include <QDBusReply>
#include <QImageReader>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
constexpr int answerTime = 1500; // Milliseconds.
// More than src/services/notice_picture.cpp gives.
constexpr qsizetype largestPicture = qsizetype(1024) * 1024;
constexpr int largestSide = 512;

QImage decoded(const QByteArray &bytes)
{
    if (bytes.isEmpty() || bytes.size() > largestPicture) {
        return {};
    }
    QByteArray content = bytes;
    QBuffer buffer(&content);
    buffer.open(QIODevice::ReadOnly);
    QImageReader reader(&buffer, "png");
    const QSize size = reader.size();
    return size.isValid() && size.width() <= largestSide && size.height() <= largestSide ? reader.read() : QImage();
}

QImage read(const QDBusConnection &bus, const QString &id, int side)
{
    const QString service = QString::fromLatin1(NoticeBook::service);
    QDBusMessage message =
        QDBusMessage::createMethodCall(service, QString::fromLatin1(NoticeBook::path), service, u"Picture"_s);
    message.setArguments({id});
    message.setAutoStartService(false);
    const QDBusReply<QByteArray> reply = bus.call(message, QDBus::Block, answerTime);
    const QImage original = decoded(reply.value());
    return original.isNull() ? QImage()
                             : drawSentPicture(original, SentPicture::Photo, side > 0 ? side : original.width());
}
} // namespace

NoticePictures::NoticePictures(QDBusConnection bus) : m_bus(std::move(bus))
{
    m_threads.setMaxThreadCount(2);
}

QQuickImageResponse *NoticePictures::requestImageResponse(const QString &id, const QSize &requestedSize)
{
    return answerWith(m_threads, [bus = m_bus, id = id.section(u'/', 0, 0), side = requestedSize.width()] {
        return read(bus, id, side);
    });
}
} // namespace Orla
