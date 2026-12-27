#include "corners_effect.h"

#include <effect/effect.h>

using Orla::CornersEffect;
KWIN_EFFECT_FACTORY_SUPPORTED(CornersEffect, "corners_plugin.json", return KWin::OffscreenEffect::supported();)

#include "corners_plugin.moc"
