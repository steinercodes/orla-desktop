pragma ComponentBehavior: Bound
import QtQml
import org.kde.kwin as Compositor
import Orla.Switcher

// KWin finds the windows, follows the keys and switches. A window inside of it only shows from an Instantiator.
Compositor.TabBoxSwitcher {
    id: root

    Instantiator {
        active: root.visible

        SwitcherWindow {
            monitor: root.screenGeometry
            windows: root.model
            currentIndex: root.currentIndex
            onChosen: index => root.model.activate(index)
        }
    }
}
