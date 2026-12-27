#include "corners_effect.h"

#include <effect/effect.h>

#ifdef ORLA_FOREIGN_KWIN_VERSION
// Stands for a plugin that was not rebuilt after a KWin update.
#undef EffectPluginFactory_iid
#define EffectPluginFactory_iid "org.kde.kwin.EffectPluginFactory0.0.0"
#endif

using orla::proof::CornersEffect;
KWIN_EFFECT_FACTORY_SUPPORTED(CornersEffect, "corners_plugin.json", return KWin::OffscreenEffect::supported();)

#include "corners_plugin.moc"
