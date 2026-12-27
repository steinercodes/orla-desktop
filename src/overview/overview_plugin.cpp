#include "overview_effect.h"

#include <effect/effect.h>

using Orla::OverviewEffect;
KWIN_EFFECT_FACTORY_SUPPORTED(OverviewEffect, "overview_plugin.json", return KWin::OffscreenEffect::supported();)

#include "overview_plugin.moc"
