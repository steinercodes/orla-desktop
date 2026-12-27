#pragma once

#include <QDBusConnection>
#include <QQuickAsyncImageProvider>
#include <QThreadPool>

namespace Orla
{
// image://notice/PICTURE, with Notice::picture, for another program than the shell: it asks the shell for each one
// (src/shell/notice_commands.h) when it is about to be seen.
class NoticePictures : public QQuickAsyncImageProvider
{
public:
    explicit NoticePictures(QDBusConnection bus = QDBusConnection::sessionBus());

    QQuickImageResponse *requestImageResponse(const QString &id, const QSize &requestedSize) override;

private:
    QDBusConnection m_bus;
    QThreadPool m_threads;
};
} // namespace Orla
