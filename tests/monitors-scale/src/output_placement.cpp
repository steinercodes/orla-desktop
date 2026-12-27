#include "output_placement.h"

#include <LayerShellQt/Window>

#include <QGuiApplication>
#include <QScreen>

namespace orla::proof {

OutputPlacement::OutputPlacement(QObject *parent)
    : QObject(parent)
{
    connect(this, &OutputPlacement::changed, this, &OutputPlacement::apply);
}

void OutputPlacement::apply()
{
    if (!m_window || m_output.isEmpty()) {
        return;
    }
    const QList<QScreen *> screens = QGuiApplication::screens();
    for (QScreen *screen : screens) {
        if (screen->name() == m_output) {
            // Qt's own choice gives the sizes of the screen, but is lost before the surface is created.
            m_window->setScreen(screen);
            LayerShellQt::Window::get(m_window)->setScreen(screen);
        }
    }
}

} // namespace orla::proof
