#pragma once

#include "choice.h"

#include "qwayland-zkde-screencast-unstable-v1.h"

#include <QObject>
#include <QtWaylandClient/QWaylandClientExtension>

#include <memory>

namespace Orla
{
// One live picture of a monitor or a window, which the compositor sends through PipeWire. Deleting it stops it.
class ScreenStream : public QObject, private QtWayland::zkde_screencast_stream_unstable_v1
{
    Q_OBJECT

public:
    explicit ScreenStream(::zkde_screencast_stream_unstable_v1 *stream);
    ~ScreenStream() override;
    Q_DISABLE_COPY_MOVE(ScreenStream)

Q_SIGNALS:
    void created(uint node, quint64 serial);
    // Nothing more arrives. The text is empty for one that was running.
    void ended(const QString &error);

private:
    void zkde_screencast_stream_unstable_v1_created(uint32_t node) override;
    void zkde_screencast_stream_unstable_v1_serial(uint32_t high, uint32_t low) override;
    void zkde_screencast_stream_unstable_v1_closed() override;
    void zkde_screencast_stream_unstable_v1_failed(const QString &error) override;

    quint64 m_serial = 0;
};

// What the compositor offers to share. KWin gives it only to programs that are not sandboxed (ADR 0001).
class ScreenCaster : public QWaylandClientExtensionTemplate<ScreenCaster>, public QtWayland::zkde_screencast_unstable_v1
{
    Q_OBJECT

public:
    // The values are those of the cursor modes in org.freedesktop.impl.portal.ScreenCast.
    enum class Cursor : quint8 {
        Hidden = pointer_hidden,
        Embedded = pointer_embedded,
        Metadata = pointer_metadata,
    };

    explicit ScreenCaster(QObject *parent = nullptr);
    ~ScreenCaster() override;
    Q_DISABLE_COPY_MOVE(ScreenCaster)

    // Null when the choice is gone, or when the compositor does not offer this.
    [[nodiscard]] std::unique_ptr<ScreenStream> start(const Choice &choice, Cursor cursor);
};
} // namespace Orla
