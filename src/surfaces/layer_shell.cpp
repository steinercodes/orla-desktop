#include "layer_shell.h"

#include <QGuiApplication>

namespace Orla
{
using Shell = LayerShellQt::Window;

QScreen *findScreen(const QString &name)
{
    for (QScreen *screen : QGuiApplication::screens()) {
        if (screen->name() == name) {
            return screen;
        }
    }
    return nullptr;
}

Shell::Anchors anchorsOf(Qt::Edges edges)
{
    Shell::Anchors anchors;
    anchors.setFlag(Shell::AnchorTop, edges.testFlag(Qt::TopEdge));
    anchors.setFlag(Shell::AnchorBottom, edges.testFlag(Qt::BottomEdge));
    anchors.setFlag(Shell::AnchorLeft, edges.testFlag(Qt::LeftEdge));
    anchors.setFlag(Shell::AnchorRight, edges.testFlag(Qt::RightEdge));
    return anchors;
}
} // namespace Orla
