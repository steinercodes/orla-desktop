#include "screen_grabber.h"

#include "pending_call.h"
#include "screenshot_file.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingReply>
#include <QDBusUnixFileDescriptor>
#include <QFuture>
#include <QGuiApplication>
#include <QLoggingCategory>
#include <QtConcurrentRun>
#include <QtGui/qguiapplication_platform.h>

#include <fcntl.h>
#include <poll.h>
#include <unistd.h>
#include <wayland-client-core.h>

#include <array>
#include <cerrno>
#include <utility>

using namespace Qt::StringLiterals;

Q_LOGGING_CATEGORY(lcGrabber, "orla.portal.picture")

namespace Orla
{
namespace
{
constexpr int patience = 5000; // Milliseconds without a single byte.

// The request to KWin takes another connection, which could overtake the removal of a question.
void waitForCompositor()
{
    const auto *application = qGuiApp->nativeInterface<QNativeInterface::QWaylandApplication>();
    if (!application) {
        return;
    }
    // A queue of its own, so that no other event is handled in here.
    wl_event_queue *queue = wl_display_create_queue(application->display());
    wl_display_roundtrip_queue(application->display(), queue);
    wl_event_queue_destroy(queue);
}

QByteArray readAll(const QDBusUnixFileDescriptor &descriptor)
{
    QByteArray data;
    std::array<char, 1U << 16U> buffer{};
    while (true) {
        pollfd state{.fd = descriptor.fileDescriptor(), .events = POLLIN, .revents = 0};
        const int ready = ::poll(&state, 1, patience);
        const ssize_t count =
            ready > 0 ? ::read(descriptor.fileDescriptor(), buffer.data(), buffer.size()) : ssize_t(-1);
        if ((ready < 0 || (ready > 0 && count < 0)) && errno == EINTR) {
            continue;
        }
        if (count <= 0) {
            return count == 0 ? data : QByteArray();
        }
        data.append(buffer.data(), count);
    }
}
} // namespace

void ScreenGrabber::grab(const std::optional<Choice> &choice, Callback callback)
{
    std::array<int, 2> ends{};
    if (::pipe2(ends.data(), O_CLOEXEC) != 0) {
        callback({});
        return;
    }
    QDBusUnixFileDescriptor readEnd;
    readEnd.giveFileDescriptor(ends[0]);
    QDBusUnixFileDescriptor writeEnd;
    writeEnd.giveFileDescriptor(ends[1]);

    QVariantMap options{{u"native-resolution"_s, true}};
    QString method = u"CaptureWorkspace"_s;
    QVariantList arguments;
    if (choice) {
        const bool window = choice->kind == ChoiceKind::Window;
        method = window ? u"CaptureWindow"_s : u"CaptureScreen"_s;
        arguments.append(choice->id);
        if (window) {
            options.insert(u"include-decoration"_s, true);
            options.insert(u"include-shadow"_s, false);
        }
    }
    arguments << options << QVariant::fromValue(writeEnd);

    waitForCompositor();
    auto message = QDBusMessage::createMethodCall(u"org.kde.KWin"_s, u"/org/kde/KWin/ScreenShot2"_s,
                                                  u"org.kde.KWin.ScreenShot2"_s, method);
    message.setArguments(arguments);
    whenAnswered(QDBusConnection::sessionBus().asyncCall(message), this,
                 [this, readEnd, callback = std::move(callback)](const QDBusPendingCall &answer) {
                     const QDBusPendingReply<QVariantMap> reply = answer;
                     if (reply.isError()) {
                         qCWarning(lcGrabber) << "KWin refused the picture:" << reply.error().name();
                         callback({});
                         return;
                     }
                     const QVariantMap description = reply.value();
                     QtConcurrent::run([description, readEnd] {
                         return imageOfCapture(description, readAll(readEnd));
                     }).then(this, callback);
                 });
}
} // namespace Orla
