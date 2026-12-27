#include "frame_decoration.h"

#include "frame_button.h"

#include <KDecoration3/DecoratedWindow>
#include <KDecoration3/DecorationSettings>
#include <KDecoration3/DecorationShadow>
#include <KWindowEffects>

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QFontDatabase>
#include <QMouseEvent>
#include <QPainter>
#include <QRegion>

#include <algorithm>
#include <cmath>
#include <functional>

using namespace Qt::StringLiterals;
using KDecoration3::DecoratedWindow;
using KDecoration3::DecorationSettings;

namespace Orla
{
namespace
{
constexpr int symbolsDuration = 140;
constexpr int answerTime = 1000; // How long a click may wait for a shell that does not answer.

// Those of Orla come with the frame, and are not installed in the system.
QString addedFont(const QString &file, const QString &otherwise)
{
    return QFontDatabase::applicationFontFamilies(QFontDatabase::addApplicationFont(u":/orla/fonts/"_s + file))
        .value(0, otherwise);
}

// As Theme.fontFamily.
QString fontFamily(const QString &choice)
{
    if (choice == "mono"_L1) {
        static const QString family = addedFont(u"JetBrainsMono.ttf"_s, u"monospace"_s);
        return family;
    }
    static const QString family = addedFont(u"Onest.ttf"_s, u"sans-serif"_s);
    return choice == "serif"_L1 ? u"serif"_s : choice == "system"_L1 ? u"sans-serif"_s : family;
}

void tellShell(QObject *context, const QString &method, const QVariantList &arguments,
               const std::function<void()> &otherwise = {})
{
    QDBusMessage message =
        QDBusMessage::createMethodCall(u"org.orla.Shell"_s, u"/org/orla/Windows"_s, u"org.orla.Windows"_s, method);
    message.setArguments(arguments);
    message.setAutoStartService(false);
    auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(message, answerTime), context);
    QObject::connect(watcher, &QDBusPendingCallWatcher::finished, context, [watcher, otherwise] {
        if (watcher->isError() && otherwise) {
            otherwise();
        }
        watcher->deleteLater();
    });
}
} // namespace

FrameDecoration::FrameDecoration(QObject *parent, const QVariantList &args)
    : Decoration(parent, args), m_preferences(FramePreferences::shared())
{
}

bool FrameDecoration::init()
{
    const DecoratedWindow *client = window();
    for (const CaptionAction action : {CaptionAction::Minimize, CaptionAction::Maximize, CaptionAction::Close}) {
        auto *button = new FrameButton(action, this);
        connect(button, &FrameButton::hoveredChanged, this, &FrameDecoration::updateSymbols);
        connect(button, &FrameButton::layoutsRequested, this, &FrameDecoration::askForLayouts);
        connect(button, &FrameButton::layoutsLeft, this, [this] {
            if (std::exchange(m_askedForLayouts, false)) {
                tellShell(this, u"LeaveLayouts"_s, {});
            }
        });
        m_buttons.append({action, button});
    }
    connect(&m_symbols, &QVariantAnimation::valueChanged, this, [this] { update(m_layout.capsule); });

    connect(client, &DecoratedWindow::sizeChanged, this, &FrameDecoration::updateLayout);
    for (const auto capability : {&DecoratedWindow::minimizeableChanged, &DecoratedWindow::maximizeableChanged,
                                  &DecoratedWindow::closeableChanged}) {
        connect(client, capability, this, &FrameDecoration::updateLayout);
    }
    connect(client, &DecoratedWindow::activeChanged, this, &FrameDecoration::updateColors);
    connect(client, &DecoratedWindow::maximizedChanged, this, &FrameDecoration::updateRadius);
    connect(client, &DecoratedWindow::captionChanged, this, [this] { update(titleBar()); });
    connect(client, &DecoratedWindow::iconChanged, this, [this] { update(titleBar()); });
    connect(m_preferences.get(), &FramePreferences::changed, this, &FrameDecoration::updateAll);
    // KWin also says so when its blur starts or stops.
    connect(settings().get(), &DecorationSettings::reconfigured, this, &FrameDecoration::updateColors);

    // The edges for resizing reach outside of the visible frame, as in design/Main.dc.html.
    setResizeOnlyBorders(QMarginsF(4, 4, 4, 4));
    setOpaque(false);
    setBorders(isSeamless() ? seamlessBorders() : frameBorders());
    updateAll();
    return true;
}

int FrameDecoration::duration(int milliseconds) const
{
    const Appearance &appearance = m_preferences->appearance();
    return appearance.motion && !appearance.powerSaving ? milliseconds : 0;
}

void FrameDecoration::updateAll()
{
    updateRadius();
    updateColors();
    updateLayout();
    Q_EMIT contentRadiusChanged();
}

void FrameDecoration::updateColors()
{
    const Appearance &appearance = m_preferences->appearance();
    const bool active = window()->isActive();
    const bool dark = m_preferences->dark();
    m_colors = frameColors(appearance, dark, active, KWindowEffects::isEffectAvailable(KWindowEffects::BlurBehind));
    setShadow(m_preferences->shadows().get(dark, active, m_colors.rim, appearance.windowRadius));
    update();
}

void FrameDecoration::updateLayout()
{
    const DecoratedWindow *client = window();
    const QSizeF size = client->size().grownBy(borders());
    QList<CaptionAction> actions;
    if (client->isMinimizeable()) {
        actions.append(CaptionAction::Minimize);
    }
    if (client->isMaximizeable()) {
        actions.append(CaptionAction::Maximize);
    }
    if (client->isCloseable()) {
        actions.append(CaptionAction::Close);
    }
    m_layout = frameLayout(size, arrangement(), actions);
    setTitleBar({0, 0, size.width(), titleHeight});
    for (const auto &[action, button] : std::as_const(m_buttons)) {
        const auto place = std::ranges::find(m_layout.buttons, action, &CaptionPlace::action);
        button->setVisible(place != m_layout.buttons.cend());
        if (button->isVisible()) {
            button->place(*place);
        }
    }
    updateBlur();
    update();
}

void FrameDecoration::updateBlur()
{
    // KWin does not draw what is behind an opaque client, so a region that surrounds the client would blur undrawn
    // pixels into the frame (spec 0006, R4). The effect for the corners makes KWin draw it.
    const QRectF region = m_blursAll ? rect() : titleBar();
    setBlurRegion(QRegion(region.toAlignedRect()));
}

bool FrameDecoration::isSeamless() const
{
    return window()->windowClass().contains("org.orla."_L1);
}

qreal FrameDecoration::contentRadius() const
{
    return isSeamless() ? 0. : std::max(0., m_preferences->appearance().windowRadius - contentInset);
}

void FrameDecoration::setBlursAll(bool all)
{
    m_blursAll = all;
    updateBlur();
}

void FrameDecoration::updateRadius()
{
    const bool squared = window()->isMaximized() && arrangement().gap < squeezedGap;
    m_radius = squared ? 0 : m_preferences->appearance().windowRadius;
    setBorderRadius(KDecoration3::BorderRadius(m_radius));
    update();
}

void FrameDecoration::updateSymbols()
{
    const bool hovered = std::ranges::any_of(m_buttons, [](const auto &entry) { return entry.second->isHovered(); });
    m_symbols.go(hovered, duration(symbolsDuration));
}

QPainterPath FrameDecoration::buttonOutline(const QRectF &button) const
{
    QPainterPath path;
    const qreal radius = buttonRadius(arrangement());
    path.addRoundedRect(button, radius, radius);
    if (radius == 0) {
        QPainterPath whole;
        whole.addRoundedRect(rect(), m_radius, m_radius);
        path = path.intersected(whole);
    }
    return path;
}

void FrameDecoration::mousePressEvent(QMouseEvent *event)
{
    Decoration::mousePressEvent(event);
    // Before KWin, which would open its own menu.
    if (!event->isAccepted() && event->button() == Qt::RightButton && titleBar().contains(event->position())) {
        event->accept();
        askForMenu(event->position());
    }
}

void FrameDecoration::askForMenu(const QPointF &position)
{
    const auto showOwnOfKWin = [this, position] { requestShowWindowMenu(QRect(position.toPoint(), QSize(1, 1))); };
    if (m_windowId.isNull()) {
        showOwnOfKWin();
        return;
    }
    tellShell(this, u"ShowMenu"_s, {m_windowId.toString(), position.x(), position.y()}, showOwnOfKWin);
}

void FrameDecoration::askForLayouts(bool keyboard)
{
    const auto place = std::ranges::find(m_layout.buttons, CaptionAction::Maximize, &CaptionPlace::action);
    if (m_windowId.isNull() || place == m_layout.buttons.cend()) {
        return;
    }
    m_askedForLayouts = true;
    tellShell(this, u"ShowLayouts"_s,
              {m_windowId.toString(), place->drawn.center().x(), place->drawn.bottom(), keyboard});
}

void FrameDecoration::paint(QPainter *painter, const QRectF &repaintArea)
{
    const qreal scale = window()->scale();
    const FrameEdges edges = frameEdges(rect().size(), scale);
    const qreal half = edges.line / 2;

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);
    painter->setCompositionMode(QPainter::CompositionMode_Source);
    painter->fillRect(repaintArea, Qt::transparent);
    painter->setCompositionMode(QPainter::CompositionMode_SourceOver);
    painter->setPen(Qt::NoPen);
    painter->setBrush(m_colors.frame);
    // KWin clips the client and the blur to the border radius, but not what is painted here.
    painter->drawRoundedRect(edges.frame, m_radius, m_radius);

    painter->setBrush(Qt::NoBrush);
    painter->setPen(QPen(m_colors.edge, edges.line));
    painter->drawRoundedRect(edges.frame.adjusted(half, half, -half, -half), std::max(0., m_radius - half),
                             std::max(0., m_radius - half));
    if (!isSeamless()) {
        painter->setPen(QPen(m_colors.line, edges.line));
        painter->drawRect(edges.content.adjusted(-half, -half, half, half));
    }

    if (titleBar().intersects(repaintArea)) {
        if (!m_layout.icon.isEmpty()) {
            const QPointF position(snapped(m_layout.icon.left(), scale), snapped(m_layout.icon.top(), scale));
            painter->translate(position);
            window()->icon().paint(painter, QRect(QPoint(), m_layout.icon.size().toSize()));
            painter->translate(-position);
        }
        paintCaption(painter);
        if (arrangement().buttonStyle == "capsule"_L1) {
            painter->setPen(Qt::NoPen);
            painter->setBrush(m_colors.fill);
            painter->drawRoundedRect(m_layout.capsule, capsuleRadius, capsuleRadius);
        }
        for (const auto &[action, button] : std::as_const(m_buttons)) {
            button->paint(painter, repaintArea);
        }
    }
    painter->restore();
}

void FrameDecoration::paintCaption(QPainter *painter) const
{
    // --f2. Qt only has fonts of whole pixels, so it is drawn larger and reduced, as in qml/Orla/Label.qml.
    const qreal size = 13.5 * m_preferences->appearance().textScale / 100;
    const int drawnSize = qRound(size * 2);
    const qreal reduction = size / drawnSize;
    QFont font(fontFamily(m_preferences->appearance().font));
    font.setPixelSize(drawnSize);
    font.setHintingPreference(QFont::PreferNoHinting);
    // The weight by its name only has an effect on the fonts of the system, and the axis on the others.
    font.setWeight(QFont::DemiBold);
    font.setVariableAxis("wght", QFont::DemiBold);

    const QFontMetricsF metrics(font);
    const qreal room = m_layout.caption.width() / reduction;
    const QString text = metrics.elidedText(window()->caption(), Qt::ElideRight, room);
    const bool centered = arrangement().titleAlignment == "center"_L1;
    const qreal left = centered ? (room - metrics.horizontalAdvance(text)) / 2 : 0;
    // Where a browser has it: the line is in the middle of the title, and its parts are whole pixels.
    const qreal scale = window()->scale();
    const qreal baseline =
        (titleHeight + snapped(metrics.ascent() * reduction, scale) - snapped(metrics.descent() * reduction, scale)) /
        2;

    painter->save();
    painter->setFont(font);
    // The faintest text has only 4.3:1 on a light frame over a dark wallpaper (spec 0011, accessibility).
    painter->setPen(window()->isActive() ? m_colors.ink : m_colors.frameInk3);
    painter->translate(m_layout.caption.left(), std::floor(baseline * scale) / scale);
    painter->scale(reduction, reduction);
    painter->drawText(QPointF(left, 0), text);
    painter->restore();
}
} // namespace Orla
