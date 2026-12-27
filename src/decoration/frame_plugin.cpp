#include "frame_decoration.h"

#include <KPluginFactory>

using Orla::FrameDecoration;
K_PLUGIN_FACTORY_WITH_JSON(OrlaFrameFactory, "frame_plugin.json", registerPlugin<FrameDecoration>();)

#include "frame_plugin.moc"
