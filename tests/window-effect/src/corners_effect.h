#pragma once

#include <effect/offscreeneffect.h>

#include <QHash>

#include <memory>

namespace KWin {
class GLShader;
}

namespace orla::proof {

// Rounds the client area of windows whose frame asks for it, as .sheet in design/orla-kit.css.
// Runs inside the KWin process. The frame takes part through two properties: contentRadius says how much
// to round, and contentRounded tells it that the effect is doing so.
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

private:
    void manage(KWin::EffectWindow *window);
    void update(KWin::EffectWindow *window);

    std::unique_ptr<KWin::GLShader> m_shader;
    QHash<KWin::EffectWindow *, float> m_radiusByWindow;
};

} // namespace orla::proof
