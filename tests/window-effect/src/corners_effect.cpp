#include "corners_effect.h"

#include "client_area.h"

#include <KDecoration3/Decoration>

#include <core/output.h>
#include <core/pixelgrid.h>
#include <effect/effecthandler.h>
#include <effect/effectwindow.h>
#include <opengl/glshader.h>
#include <opengl/glshadermanager.h>

#include <QLoggingCategory>

Q_LOGGING_CATEGORY(lcCorners, "orla.proof.corners", QtWarningMsg)

using namespace Qt::StringLiterals;
using KWin::EffectWindow;
using KWin::ShaderManager;
using KWin::ShaderTrait;

namespace orla::proof {

CornersEffect::CornersEffect()
{
    if (KWin::effects->makeOpenGLContextCurrent()) {
        m_shader = ShaderManager::instance()->generateShaderFromFile(
            ShaderTrait::MapTexture | ShaderTrait::Modulate | ShaderTrait::AdjustSaturation
                | ShaderTrait::TransformColorspace,
            QString(), u":/orla/corners.frag"_s);
    }
    if (!m_shader) {
        qCWarning(lcCorners) << "Shader not available; windows keep square client corners";
        return;
    }

    connect(KWin::effects, &KWin::EffectsHandler::windowAdded, this, &CornersEffect::manage);
    connect(KWin::effects, &KWin::EffectsHandler::windowDeleted, this,
            [this](EffectWindow *window) { m_radiusByWindow.remove(window); });
    const QList<EffectWindow *> windows = KWin::effects->stackingOrder();
    for (EffectWindow *window : windows) {
        manage(window);
    }
}

CornersEffect::~CornersEffect()
{
    for (const EffectWindow *window : m_radiusByWindow.keys()) {
        if (KDecoration3::Decoration *frame = window->decoration()) {
            frame->setProperty("contentRounded", false);
        }
    }
}

void CornersEffect::manage(EffectWindow *window)
{
    connect(window, &EffectWindow::windowDecorationChanged, this, &CornersEffect::update);
    update(window);
}

void CornersEffect::update(EffectWindow *window)
{
    KDecoration3::Decoration *frame = window->decoration();
    // Other frames, client-side decorations and shell surfaces do not have this property.
    const float radius = frame ? frame->property("contentRadius").toFloat() : 0;
    if (radius <= 0) {
        m_radiusByWindow.remove(window);
        unredirect(window);
        return;
    }
    m_radiusByWindow.insert(window, radius);
    redirect(window);
    setShader(window, m_shader.get());
    frame->setProperty("contentRounded", true);
    window->addRepaintFull();
}

void CornersEffect::prePaintWindow(KWin::RenderView *view, EffectWindow *window, KWin::WindowPrePaintData &data)
{
    if (m_radiusByWindow.contains(window)) {
        // The corners show what is behind the window, which KWin skips for opaque clients.
        data.setTranslucent();
    }
    KWin::effects->prePaintWindow(view, window, data);
}

void CornersEffect::apply(EffectWindow *window, int, KWin::WindowPaintData &, KWin::WindowQuadList &)
{
    const qreal scale = window->screen()->scale();
    const KWin::RectF image = KWin::snapToPixels(window->expandedGeometry(), scale);
    KWin::ShaderBinder binder(m_shader.get());
    m_shader->setUniform("clientArea", clientAreaInImage(image, window->pos(), window->contentsRect(), scale));
    m_shader->setUniform("radius", m_radiusByWindow.value(window) * static_cast<float>(scale));
    m_shader->setUniform("lineWidth", lineWidth(scale));
}

bool CornersEffect::isActive() const
{
    return !m_radiusByWindow.isEmpty();
}

int CornersEffect::requestedEffectChainPosition() const
{
    // After the blur of KWin (20), which must see the window on the screen and not in the image.
    return 90;
}

} // namespace orla::proof
