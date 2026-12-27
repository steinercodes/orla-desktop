#pragma once

#include "window_place.h"

#include <effect/offscreeneffect.h>
#include <effect/timeline.h>

#include <QDBusContext>
#include <QHash>
#include <QString>

#include <memory>

namespace KWin
{
class GLShader;
}

namespace Orla
{
// Draws windows smaller and at another place while the overview of the shell is open. It runs inside of KWin, and
// decides nothing: the shell says where each window goes, and draws everything around them. Windows that the shell did
// not name are not drawn meanwhile. When the shell ends, everything goes back.
//
// Only the owner of org.orla.Shell may call it, as org.orla.Overview at /org/orla/Overview of KWin.
class OverviewEffect : public KWin::OffscreenEffect, protected QDBusContext
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.orla.Overview")

public:
    OverviewEffect();
    ~OverviewEffect() override;

    void prePaintScreen(KWin::ScreenPrePaintData &data) override;
    void prePaintWindow(KWin::RenderView *view, KWin::EffectWindow *window, KWin::WindowPrePaintData &data) override;
    bool paintWindow(const KWin::RenderTarget &target, const KWin::RenderViewport &viewport, KWin::EffectWindow *window,
                     int mask, const KWin::Region &region, KWin::WindowPaintData &data) override;
    void postPaintScreen() override;
    [[nodiscard]] bool isActive() const override;
    [[nodiscard]] int requestedEffectChainPosition() const override;

public Q_SLOTS:
    // The places of all windows, as in window_place.h. Asked again, they go from where they are to the new places.
    Q_SCRIPTABLE void Show(const QString &places);
    // Follows the pointer with the middle of one window, which is transparent until the next call of Show.
    Q_SCRIPTABLE void Drag(const QString &window, double x, double y);
    // Everything goes back.
    Q_SCRIPTABLE void Hide(int duration);

protected:
    void apply(KWin::EffectWindow *window, int mask, KWin::WindowPaintData &data, KWin::WindowQuadList &quads) override;

private:
    struct Held {
        WindowPlace from{};
        std::optional<WindowPlace> to{}; // Without one, the real place of the window, wherever that is by then.
        KWin::TimeLine movement{};
        double opacityFrom = 1;
        double opacityTo = 1;
        KWin::TimeLine fade{};

        [[nodiscard]] WindowPlace now(const KWin::EffectWindow *window) const;
        [[nodiscard]] double opacity() const;
        [[nodiscard]] bool isMoving() const;
    };

    [[nodiscard]] bool isFromShell();
    void setShell(const QString &owner);
    void hold(KWin::EffectWindow *window, const WindowPlace &place, std::chrono::milliseconds duration);
    static void move(KWin::EffectWindow *window, Held &held, const std::optional<WindowPlace> &to,
                     std::chrono::milliseconds duration);
    static void fade(Held &held, double opacity, std::chrono::milliseconds duration);
    void goBack(std::chrono::milliseconds duration);
    void release(KWin::EffectWindow *window);
    void claimScreen();
    void setBlur(KWin::EffectWindow *window);
    [[nodiscard]] bool isHidden(const KWin::EffectWindow *window) const;

    std::unique_ptr<KWin::GLShader> m_shader;
    QHash<KWin::EffectWindow *, Held> m_held;
    QString m_shell; // The owner of its name in the bus.
    bool m_open = false;
};
} // namespace Orla
