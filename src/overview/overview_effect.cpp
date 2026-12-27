#include "overview_effect.h"

#include <core/region.h>
#include <effect/effecthandler.h>
#include <effect/effectwindow.h>
#include <opengl/glshader.h>
#include <opengl/glshadermanager.h>

#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusServiceWatcher>
#include <QLoggingCategory>

#include <algorithm>
#include <utility>

Q_LOGGING_CATEGORY(lcOverview, "orla.overview", QtWarningMsg)

using namespace std::chrono_literals;
using namespace Qt::StringLiterals;
using KWin::EffectWindow;
using KWin::ShaderManager;
using KWin::ShaderTrait;

namespace Orla
{
namespace
{
const QString path = u"/org/orla/Overview"_s;
const QString shellName = u"org.orla.Shell"_s;
// ovDrag() in design/Main.dc.html.
constexpr double draggedOpacity = 0.35;
constexpr auto fadeDuration = 200ms;
// .win in design/orla-kit.css.
constexpr auto movementDuration = 340ms;

// --ease of design/orla-kit.css.
QEasingCurve easing()
{
    QEasingCurve curve(QEasingCurve::BezierSpline);
    curve.addCubicBezierSegment({.22, .8}, {.24, 1}, {1, 1});
    return curve;
}

void restart(KWin::TimeLine &line, std::chrono::milliseconds duration)
{
    line.reset();
    line.setEasingCurve(easing());
    // A line without a duration has no value at its end.
    line.setDuration(std::max(duration, 1ms));
    if (duration == 0ms) {
        line.setElapsed(1ms);
    }
}

double between(double from, double to, double progress)
{
    return from + (to - from) * progress;
}

WindowPlace realPlace(const EffectWindow *window)
{
    return {.center = QRectF(window->frameGeometry()).center(), .scale = 1};
}
} // namespace

WindowPlace OverviewEffect::Held::now(const EffectWindow *window) const
{
    const WindowPlace end = to.value_or(realPlace(window));
    const double progress = movement.value();
    return {.center = {between(from.center.x(), end.center.x(), progress),
                       between(from.center.y(), end.center.y(), progress)},
            .scale = between(from.scale, end.scale, progress)};
}

double OverviewEffect::Held::opacity() const
{
    return between(opacityFrom, opacityTo, fade.value());
}

bool OverviewEffect::Held::isMoving() const
{
    return !movement.done() || !fade.done();
}

OverviewEffect::OverviewEffect()
{
    if (KWin::effects->makeOpenGLContextCurrent()) {
        m_shader = ShaderManager::instance()->generateShaderFromFile(ShaderTrait::MapTexture | ShaderTrait::Modulate |
                                                                         ShaderTrait::AdjustSaturation |
                                                                         ShaderTrait::TransformColorspace,
                                                                     QString(), u":/orla/smooth.frag"_s);
    }
    if (!m_shader) {
        qCWarning(lcOverview) << "Shader not available; small windows are drawn without smoothing";
    }
    connect(KWin::effects, &KWin::EffectsHandler::windowDeleted, this,
            [this](EffectWindow *window) { m_held.remove(window); });
    connect(KWin::effects, &KWin::EffectsHandler::windowAdded, this, &OverviewEffect::setBlur);
    connect(KWin::effects, &KWin::EffectsHandler::activeFullScreenEffectChanged, this, &OverviewEffect::claimScreen);
    // Nothing of this may be over the question for the password.
    connect(KWin::effects, &KWin::EffectsHandler::screenAboutToLock, this, [this] { goBack(0ms); });

    QDBusConnection bus = QDBusConnection::sessionBus();
    auto *watcher = new QDBusServiceWatcher(shellName, bus, QDBusServiceWatcher::WatchForOwnerChange, this);
    connect(watcher, &QDBusServiceWatcher::serviceOwnerChanged, this,
            [this](const QString &, const QString &, const QString &owner) { setShell(owner); });
    // KWin must not wait for an answer.
    auto *question =
        new QDBusPendingCallWatcher(bus.interface()->asyncCallWithArgumentList(u"GetNameOwner"_s, {shellName}), this);
    connect(question, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *answered) {
        const QDBusPendingReply<QString> answer = *answered;
        if (!answer.isError() && m_shell.isEmpty()) {
            setShell(answer.value());
        }
        answered->deleteLater();
    });
    if (!bus.registerObject(path, this, QDBusConnection::ExportScriptableSlots)) {
        qCWarning(lcOverview) << "The shell cannot open the overview:" << bus.lastError().message();
    }
}

OverviewEffect::~OverviewEffect()
{
    QDBusConnection::sessionBus().unregisterObject(path);
    goBack(0ms);
    const QList<EffectWindow *> windows = m_held.keys();
    std::ranges::for_each(windows, [this](EffectWindow *window) { release(window); });
    KWin::effects->addRepaintFull();
}

void OverviewEffect::setShell(const QString &owner)
{
    if (owner == m_shell) {
        return;
    }
    m_shell = owner;
    goBack(movementDuration);
}

bool OverviewEffect::isFromShell()
{
    if (!calledFromDBus()) {
        return false;
    }
    if (!m_shell.isEmpty() && message().service() == m_shell) {
        return true;
    }
    sendErrorReply(QDBusError::AccessDenied, u"Only the shell of Orla may call this"_s);
    return false;
}

void OverviewEffect::Show(const QString &places)
{
    if (!isFromShell()) {
        return;
    }
    if (KWin::effects->isScreenLocked()) {
        sendErrorReply(QDBusError::AccessDenied, u"The screen is locked"_s);
        return;
    }
    const std::optional<WindowPlaces> asked = readWindowPlaces(places);
    if (!asked) {
        sendErrorReply(QDBusError::InvalidArgs, u"Not a list of places"_s);
        return;
    }
    // What comes to an overview that is open appears at its place: windows of another desktop, or new ones.
    const bool wasOpen = std::exchange(m_open, true);
    const std::chrono::milliseconds duration = animationTime(asked->duration);
    const QList<EffectWindow *> windows = KWin::effects->stackingOrder();
    for (EffectWindow *window : windows) {
        if (const auto place = asked->places.constFind(window->internalId()); place != asked->places.constEnd()) {
            hold(window, *place, wasOpen && !m_held.contains(window) ? 0ms : duration);
        } else if (m_held.contains(window)) {
            release(window);
        }
    }
    claimScreen();
    KWin::effects->addRepaintFull();
}

// Meanwhile the other effects of KWin leave the windows alone: a change of the virtual desktop does not slide them.
// One that was still running gives the screen back at its end, and then it is taken again.
void OverviewEffect::claimScreen()
{
    if (m_open && KWin::effects->activeFullScreenEffect() != this) {
        KWin::effects->setActiveFullScreenEffect(this);
        std::ranges::for_each(KWin::effects->stackingOrder(), [this](EffectWindow *window) { setBlur(window); });
    }
}

// KWin blurs nothing behind a transformed window, nor behind any while an effect has the screen, unless it is told to.
void OverviewEffect::setBlur(EffectWindow *window)
{
    window->setData(KWin::WindowForceBlurRole, m_open || m_held.contains(window) ? QVariant(true) : QVariant());
}

void OverviewEffect::Drag(const QString &window, double x, double y)
{
    if (!isFromShell()) {
        return;
    }
    const QUuid id = QUuid::fromString(window);
    auto held = m_held.begin();
    while (held != m_held.end() && held.key()->internalId() != id) {
        ++held;
    }
    if (!m_open || !isPosition(x, y) || held == m_held.end()) {
        sendErrorReply(QDBusError::InvalidArgs, u"Not a window of the overview"_s);
        return;
    }
    move(held.key(), *held, WindowPlace{.center = {x, y}, .scale = held->now(held.key()).scale}, 0ms);
    if (held->opacityTo > draggedOpacity) {
        fade(*held, draggedOpacity, animationTime(fadeDuration));
    }
    KWin::effects->addRepaintFull();
}

void OverviewEffect::Hide(int duration)
{
    if (isFromShell()) {
        goBack(animationTime(std::clamp(std::chrono::milliseconds(duration), 0ms, longestMovement)));
    }
}

void OverviewEffect::hold(EffectWindow *window, const WindowPlace &place, std::chrono::milliseconds duration)
{
    auto held = m_held.find(window);
    if (held == m_held.end()) {
        held = m_held.insert(window, Held{.from = realPlace(window)});
        restart(held->movement, 0ms);
        restart(held->fade, 0ms);
        setBlur(window);
        if (m_shader) {
            redirect(window);
            setShader(window, m_shader.get());
        }
    }
    move(window, *held, place, duration);
    if (held->opacityTo < 1) {
        fade(*held, 1, animationTime(fadeDuration));
    }
}

void OverviewEffect::move(EffectWindow *window, Held &held, const std::optional<WindowPlace> &to,
                          std::chrono::milliseconds duration)
{
    held.from = held.now(window);
    held.to = to;
    restart(held.movement, duration);
}

void OverviewEffect::fade(Held &held, double opacity, std::chrono::milliseconds duration)
{
    held.opacityFrom = held.opacity();
    held.opacityTo = opacity;
    restart(held.fade, duration);
}

void OverviewEffect::goBack(std::chrono::milliseconds duration)
{
    const bool wasOpen = std::exchange(m_open, false);
    if (wasOpen && KWin::effects->activeFullScreenEffect() == this) {
        KWin::effects->setActiveFullScreenEffect(nullptr);
        std::ranges::for_each(KWin::effects->stackingOrder(), [this](EffectWindow *window) { setBlur(window); });
    }
    for (auto held = m_held.begin(); held != m_held.end(); ++held) {
        move(held.key(), *held, std::nullopt, duration);
        fade(*held, 1, duration);
    }
    KWin::effects->addRepaintFull();
}

void OverviewEffect::release(EffectWindow *window)
{
    m_held.remove(window);
    unredirect(window);
    setBlur(window);
}

bool OverviewEffect::isHidden(const EffectWindow *window) const
{
    return m_open && !m_held.contains(const_cast<EffectWindow *>(window)) && !window->isDeleted() &&
           !window->isLockScreen() &&
           (window->isNormalWindow() || window->isDialog() || window->isUtility() || window->isPopupWindow());
}

void OverviewEffect::prePaintScreen(KWin::ScreenPrePaintData &data)
{
    for (Held &held : m_held) {
        held.movement.advance(data.view);
        held.fade.advance(data.view);
    }
    data.mask |= PAINT_SCREEN_WITH_TRANSFORMED_WINDOWS; // As KWin declares it. NOLINT(bugprone-signed-bitwise)
    KWin::effects->prePaintScreen(data);
}

void OverviewEffect::prePaintWindow(KWin::RenderView *view, EffectWindow *window, KWin::WindowPrePaintData &data)
{
    if (m_held.contains(window) || isHidden(window)) {
        data.setTransformed();
        data.setTranslucent();
    }
    KWin::effects->prePaintWindow(view, window, data);
}

bool OverviewEffect::paintWindow(const KWin::RenderTarget &target, const KWin::RenderViewport &viewport,
                                 EffectWindow *window, int mask, const KWin::Region &region,
                                 KWin::WindowPaintData &data)
{
    if (isHidden(window)) {
        return true;
    }
    if (const auto held = m_held.constFind(window); held != m_held.constEnd()) {
        const WindowPlace place = held->now(window);
        // KWin makes a window smaller towards its upper left corner.
        const QRectF frame = window->frameGeometry();
        const QPointF moved = place.center - QPointF(frame.width(), frame.height()) * place.scale / 2 - frame.topLeft();
        data.translate(moved.x(), moved.y());
        data *= QVector2D(static_cast<float>(place.scale), static_cast<float>(place.scale));
        data.multiplyOpacity(held->opacity());
    }
    return KWin::effects->paintWindow(target, viewport, window, mask, region, data);
}

void OverviewEffect::apply(EffectWindow *, int, KWin::WindowPaintData &data, KWin::WindowQuadList &)
{
    KWin::ShaderBinder binder(m_shader.get());
    const double scale = data.xScale();
    m_shader->setUniform("samples", samplesFor(scale));
    m_shader->setUniform("reach", static_cast<float>(1 / scale));
}

void OverviewEffect::postPaintScreen()
{
    KWin::effects->postPaintScreen();
    bool moving = false;
    QList<EffectWindow *> back;
    for (auto held = m_held.cbegin(); held != m_held.cend(); ++held) {
        if (held->isMoving()) {
            moving = true;
        } else if (!m_open) {
            back.append(held.key());
        }
    }
    std::ranges::for_each(back, [this](EffectWindow *window) { release(window); });
    if (moving || !back.isEmpty()) {
        KWin::effects->addRepaintFull();
    }
}

bool OverviewEffect::isActive() const
{
    return m_open || !m_held.isEmpty();
}

int OverviewEffect::requestedEffectChainPosition() const
{
    // After the blur of KWin (20), which must see the windows on the screen, and before the corners (90), which are a
    // part of their picture.
    return 85;
}
} // namespace Orla
