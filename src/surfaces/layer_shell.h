#pragma once

#include <LayerShellQt/Window>

#include <QScreen>
#include <QString>

namespace Orla
{
[[nodiscard]] QScreen *findScreen(const QString &name);
[[nodiscard]] LayerShellQt::Window::Anchors anchorsOf(Qt::Edges edges);
} // namespace Orla
