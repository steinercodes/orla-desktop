#include "orla_decoration.h"

#include "caption_button.h"
#include "frame_layout.h"
#include "frame_shadow.h"

#include <KConfigGroup>
#include <KDecoration3/DecoratedWindow>
#include <KDecoration3/DecorationSettings>
#include <KDecoration3/DecorationShadow>
#include <KPluginFactory>
#include <KSharedConfig>
#include <KWindowEffects>

#include <QPainter>
#include <QRegion>

#include <algorithm>

using namespace Qt::StringLiterals;
using KDecoration3::DecoratedWindow;
using KDecoration3::DecorationButtonType;
using KDecoration3::DecorationSettings;
using KDecoration3::DecorationShadow;

namespace orla::proof {

namespace {

std::shared_ptr<DecorationShadow> sharedShadow(bool active)
{
    // Costly to draw and equal for every window, so windows share it while any of them exists.
    static std::weak_ptr<DecorationShadow> cache[2];
    std::shared_ptr<DecorationShadow> shadow = cache[active].lock();
    if (!shadow) {
        const FrameShadow source = frameShadow(active);
        shadow = std::make_shared<DecorationShadow>();
        shadow->setShadow(source.image);
        shadow->setInnerShadowRect(source.stretchable);
        shadow->setPadding(source.padding);
        cache[active] = shadow;
    }
    return shadow;
}

} // namespace

OrlaDecoration::OrlaDecoration(QObject *parent, const QVariantList &args)
    : Decoration(parent, args)
{
}

bool OrlaDecoration::init()
{
    const DecoratedWindow *client = window();
    m_minimize = new CaptionButton(DecorationButtonType::Minimize, this);
    m_maximize = new CaptionButton(DecorationButtonType::Maximize, this);
    m_close = new CaptionButton(DecorationButtonType::Close, this);

    connect(client, &DecoratedWindow::sizeChanged, this, &OrlaDecoration::updateLayout);
    connect(client, &DecoratedWindow::activeChanged, this, [this] {
        updateShadow();
        update();
    });
    connect(client, &DecoratedWindow::maximizedChanged, this, &OrlaDecoration::updateRadius);
    connect(client, &DecoratedWindow::captionChanged, this, [this] { update(titleBar()); });
    connect(client, &DecoratedWindow::iconChanged, this, [this] { update(titleBar()); });
    connect(settings().get(), &DecorationSettings::reconfigured, this, &OrlaDecoration::readSettings);

    // Same reach as the resize handles of the prototype, outside the visible frame.
    setResizeOnlyBorders(QMarginsF(4, 4, 4, 4));
    setOpaque(false);
    readSettings();
    updateRadius();
    updateLayout();
    updateShadow();
    return true;
}

FrameStyle OrlaDecoration::currentStyle() const
{
    const bool canBlur = KWindowEffects::isEffectAvailable(KWindowEffects::BlurBehind);
    return frameStyle(window()->isActive(), canBlur ? m_glass : 0);
}

void OrlaDecoration::readSettings()
{
    const KConfigGroup group = KSharedConfig::openConfig(u"kwinrc"_s)->group(u"OrlaDecorationProof"_s);
    m_glass = std::clamp(group.readEntry("Glass", 62), 0, 100) / 100.0;
    update();
}

void OrlaDecoration::updateLayout()
{
    const QMarginsF borders = frameLayout({}).borders;
    setBorders(borders);
    const FrameLayout layout = frameLayout(window()->size().grownBy(borders));
    setTitleBar(layout.titleBar);
    m_minimize->setGeometry(layout.minimize);
    m_maximize->setGeometry(layout.maximize);
    m_close->setGeometry(layout.close);
    updateBlur();
    update();
}

void OrlaDecoration::updateBlur()
{
    // KWin 6.8 does not draw what is behind an opaque client, so a region that surrounds the client would blur
    // undrawn pixels into the frame (spec 0006, R4). The corners effect makes KWin draw it.
    const QRectF region = m_contentRounded ? rect() : titleBar();
    setBlurRegion(QRegion(region.toAlignedRect()));
}

qreal OrlaDecoration::contentRadius() const
{
    return sheetRadius;
}

bool OrlaDecoration::isContentRounded() const
{
    return m_contentRounded;
}

void OrlaDecoration::setContentRounded(bool rounded)
{
    m_contentRounded = rounded;
    updateBlur();
}

void OrlaDecoration::updateRadius()
{
    // The prototype squares maximized windows when there is no gap around them, as in KWin.
    m_radius = window()->isMaximized() ? 0 : windowRadius;
    setBorderRadius(KDecoration3::BorderRadius(m_radius));
    update();
}

void OrlaDecoration::updateShadow()
{
    setShadow(sharedShadow(window()->isActive()));
}

void OrlaDecoration::paint(QPainter *painter, const QRectF &repaintArea)
{
    const FrameStyle colors = currentStyle();
    const FrameLayout layout = frameLayout(rect().size());
    const FrameEdges edges = frameEdges(rect().size(), window()->scale());
    const qreal half = edges.line / 2;

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);
    painter->setCompositionMode(QPainter::CompositionMode_Source);
    painter->fillRect(repaintArea, Qt::transparent);
    painter->setCompositionMode(QPainter::CompositionMode_SourceOver);
    painter->setPen(Qt::NoPen);
    painter->setBrush(colors.frame);
    // KWin clips the client and the blur to the border radius, but not what is painted here.
    painter->drawRoundedRect(edges.frame, m_radius, m_radius);

    painter->setBrush(Qt::NoBrush);
    painter->setPen(QPen(colors.edge, edges.line));
    painter->drawRoundedRect(edges.frame.adjusted(half, half, -half, -half), std::max(0.0, m_radius - half),
                             std::max(0.0, m_radius - half));
    // Hairline around the client area.
    painter->setPen(QPen(colors.line, edges.line));
    painter->drawRect(edges.content.adjusted(-half, -half, half, half));

    if (layout.titleBar.intersects(repaintArea)) {
        window()->icon().paint(painter, layout.icon.toAlignedRect());
        paintCaption(painter, layout.caption);
        painter->setPen(Qt::NoPen);
        painter->setBrush(colors.capsule);
        painter->drawRoundedRect(layout.capsule, capsuleRadius, capsuleRadius);
        for (CaptionButton *button : {m_minimize, m_maximize, m_close}) {
            button->paint(painter, repaintArea);
        }
    }
    painter->restore();
}

void OrlaDecoration::paintCaption(QPainter *painter, const QRectF &area) const
{
    QFont font = settings()->font();
    font.setPointSizeF(13.5 * 72 / 96); // --f2 in CSS pixels.
    font.setWeight(QFont::DemiBold);
    painter->setFont(font);
    painter->setPen(currentStyle().caption);
    const QString text = QFontMetricsF(font).elidedText(window()->caption(), Qt::ElideRight, area.width());
    painter->drawText(area, Qt::AlignLeft | Qt::AlignVCenter | Qt::TextSingleLine, text);
}

} // namespace orla::proof

using orla::proof::OrlaDecoration;
K_PLUGIN_FACTORY_WITH_JSON(OrlaDecorationFactory, "orla_decoration.json", registerPlugin<OrlaDecoration>();)

#include "orla_decoration.moc"
