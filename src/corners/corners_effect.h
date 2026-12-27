#pragma once

#include <effect/offscreeneffect.h>

#include <QHash>

#include <memory>

namespace KWin
{
class GLShader;
}

namespace Orla
{
// Rounds the content of windows with the frame of src/decoration, as .sheet in design/orla-kit.css, and lets KWin draw
// what is behind their frames. It runs inside of KWin, and shares with the frame only its properties: "contentRadius"
// says how much to round, "blursAll" that the frame can have blur on all sides, and "windowId" which window it is of.
class CornersEffect : public KWin::OffscreenEffect
{
    Q_OBJECT

public:
    CornersEffect();
    ~CornersEffect() override;

    void prePaintWindow(KWin::RenderView *view, KWin::EffectWindow *window, KWin::WindowPrePaintData &data) override;
    [[nodiscard]] bool isActive() const override;
    [[nodiscard]] int requestedEffectChainPosition() const override;

protected:
    void apply(KWin::EffectWindow *window, int mask, KWin::WindowPaintData &data, KWin::WindowQuadList &quads) override;

private Q_SLOTS:
    // From the frame, by name: the effect does not know its class.
    void updateSender();

private:
    void manage(KWin::EffectWindow *window);
    void meetFrame(KWin::EffectWindow *window);
    void update(KWin::EffectWindow *window);

    std::unique_ptr<KWin::GLShader> m_shader;
    QHash<KWin::EffectWindow *, float> m_radiusByWindow;
};
} // namespace Orla
