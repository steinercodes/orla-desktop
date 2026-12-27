#pragma once

#include "desktop.h"

#include <QDBusContext>
#include <QDBusMessage>
#include <QJsonArray>
#include <QObject>
#include <QPointF>
#include <QQmlEngine>
#include <QRect>
#include <QTimer>
#include <QVariantList>
#include <QtQmlIntegration/qqmlintegration.h>

#include <chrono>
#include <optional>

namespace Orla
{
class DesktopSettings;

// A rectangle in the coordinates of one monitor. Without a name there is none.
struct ScreenPart {
    Q_GADGET
    QML_VALUE_TYPE(screenPart)
    Q_PROPERTY(QString output MEMBER output)
    Q_PROPERTY(QRect area MEMBER area)

public:
    QString output{};
    QRect area{};

    bool operator==(const ScreenPart &) const = default;
};

// The shell's side of kwin/scripts/orla-windows, which moves the windows, and of the frames of src/decoration. The
// script tells what to draw with Report, and asks for orders with Wait, which is only answered when there is one. It is
// org.orla.Windows in the session bus, and only listens to the compositor.
class WindowPlaces : public QObject, protected QDBusContext
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_CLASSINFO("D-Bus Interface", "org.orla.Windows")

    // Whether the script is there to obey.
    Q_PROPERTY(bool available READ isAvailable NOTIFY availableChanged)
    // Where the dragged window goes when it is dropped now.
    Q_PROPERTY(Orla::ScreenPart preview READ preview NOTIFY previewChanged)
    // The space beside a window that took a part of the screen, and the windows that can fill it.
    Q_PROPERTY(Orla::ScreenPart offer READ offer NOTIFY offerChanged)
    Q_PROPERTY(QStringList offeredWindows READ offeredWindows NOTIFY offerChanged)

public:
    // Much shorter than the 25 seconds after which D-Bus gives up.
    static constexpr std::chrono::milliseconds longestWait{15000};

    explicit WindowPlaces(DesktopSettings &settings, std::chrono::milliseconds wait = longestWait,
                          QObject *parent = nullptr);
    static WindowPlaces *create(QQmlEngine *engine, QJSEngine *);

    [[nodiscard]] bool isAvailable() const
    {
        return m_available;
    }
    [[nodiscard]] ScreenPart preview() const
    {
        return m_preview;
    }
    [[nodiscard]] ScreenPart offer() const
    {
        return m_offer;
    }
    [[nodiscard]] QStringList offeredWindows() const
    {
        return m_offeredWindows;
    }

    // A place is a part of the work area: x, y, width and height from 0 to 1. "rest" are the other places of the chosen
    // layout, to offer them next. Without a monitor, the one where the window is.
    Q_INVOKABLE void take(const QString &window, const QVariantList &place, const QVariantList &rest = {},
                          const QString &output = {});
    // All windows of the monitor in use: "grid", "columns" or "cascade".
    Q_INVOKABLE void arrange(const QString &kind, const QString &output = {});
    // The place of a virtual desktop among the others, from 0.
    Q_INVOKABLE void moveDesktop(const QString &desktop, int position);
    // Puts one of the offered windows in the offered space.
    Q_INVOKABLE void fill(const QString &window);
    Q_INVOKABLE void dismiss();

public Q_SLOTS:
    Q_SCRIPTABLE QString Wait(bool fresh);
    Q_SCRIPTABLE void Report(const QString &news);
    // From the frame of a window, with a position in that window: its title was pressed with the right button.
    Q_SCRIPTABLE void ShowMenu(const QString &window, double x, double y);
    // The pointer rests on its button to maximize, or pressed it with the right button, which also asks for the
    // keyboard. The position is the middle of the lower edge of the button.
    Q_SCRIPTABLE void ShowLayouts(const QString &window, double x, double y, bool keyboard);
    Q_SCRIPTABLE void LeaveLayouts();

Q_SIGNALS:
    void menuRequested(const QString &window, const QPointF &position);
    void layoutsRequested(const QString &window, const QPointF &position, bool keyboard);
    void layoutsLeft();
    void availableChanged();
    void previewChanged();
    void offerChanged();

private:
    void order(const QJsonObject &order);
    void answer();
    void tellPreferences();
    [[nodiscard]] QJsonObject preferences(bool refit) const;
    [[nodiscard]] bool isFromCompositor() const;
    void setAvailable(bool available);
    void setPreview(const ScreenPart &preview);
    void setOffer(const ScreenPart &offer, const QStringList &windows, const QVariantList &place,
                  const QVariantList &rest);

    DesktopSettings &m_settings;
    Desktop m_told; // The preferences that the script knows.
    QJsonArray m_orders;
    std::optional<QDBusMessage> m_waiting;
    QTimer m_renewal;
    QTimer m_absence;
    bool m_available = false;
    ScreenPart m_preview;
    ScreenPart m_offer;
    QStringList m_offeredWindows;
    QVariantList m_offeredPlace;
    QVariantList m_offeredRest;
};
} // namespace Orla
