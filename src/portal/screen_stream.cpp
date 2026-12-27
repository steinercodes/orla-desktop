#include "screen_stream.h"

#include <QGuiApplication>
#include <QScreen>
#include <QtGui/qguiapplication_platform.h>
#include <QtGui/qscreen_platform.h>

#include <algorithm>
#include <utility>

namespace Orla
{
namespace
{
constexpr int protocolVersion = 6; // The first one with serial numbers.
} // namespace

ScreenStream::ScreenStream(::zkde_screencast_stream_unstable_v1 *stream)
    : QtWayland::zkde_screencast_stream_unstable_v1(stream)
{
}

ScreenStream::~ScreenStream()
{
    close();
}

void ScreenStream::zkde_screencast_stream_unstable_v1_created(uint32_t node)
{
    Q_EMIT created(node, m_serial);
}

void ScreenStream::zkde_screencast_stream_unstable_v1_serial(uint32_t high, uint32_t low)
{
    m_serial = (quint64(high) << 32U) | low;
}

void ScreenStream::zkde_screencast_stream_unstable_v1_closed()
{
    Q_EMIT ended({});
}

void ScreenStream::zkde_screencast_stream_unstable_v1_failed(const QString &error)
{
    Q_EMIT ended(error);
}

ScreenCaster::ScreenCaster(QObject *parent) : QWaylandClientExtensionTemplate(protocolVersion, parent)
{
    initialize();
}

ScreenCaster::~ScreenCaster()
{
    if (isActive()) {
        destroy();
    }
}

std::unique_ptr<ScreenStream> ScreenCaster::start(const Choice &choice, Cursor cursor)
{
    if (!isActive()) {
        return nullptr;
    }
    if (choice.kind == ChoiceKind::Window) {
        return std::make_unique<ScreenStream>(stream_window(choice.id, std::to_underlying(cursor)));
    }
    const QList<QScreen *> screens = QGuiApplication::screens();
    const auto screen = std::ranges::find(screens, choice.id, &QScreen::name);
    const auto *native =
        screen == screens.cend() ? nullptr : (*screen)->nativeInterface<QNativeInterface::QWaylandScreen>();
    if (!native) {
        return nullptr;
    }
    return std::make_unique<ScreenStream>(stream_output(native->output(), std::to_underlying(cursor)));
}
} // namespace Orla
