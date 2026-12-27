import QtQuick
import Orla
import Orla.Shell
import Orla.Surfaces

// What a menu or a panel of the shell opens in. There is one window for each, used again each time. It covers its
// monitor, so that a click elsewhere closes it. It is not a popup of the bar or the dock, because the compositor keeps
// popups with their shadow away from the place that both of them reserve.
Window {
    id: root

    // The surface that opened it. Nothing while it is closed.
    property Window owner: null
    // What is seen, in this window.
    required property Item panel
    required property int radius
    property list<rect> glass: [Qt.rect(panel.x, panel.y, panel.width, panel.height)]
    readonly property string output: layer.output
    readonly property alias layerSurface: layer
    // A question that came from it is over it, and it goes on after the answer.
    property bool stays: false
    // Where the surface that opened it still gets the pointer, to go from one of its buttons to the next.
    property rect passage: Qt.rect(0, 0, 0, 0)

    // Just before what was chosen does its work.
    signal chosen(from: Window)
    // It closed, also after something was chosen. KWin gives the keyboard to an application, and not to the bar or the dock.
    signal left(from: Window)

    function appear(surface, hole) {
        layer.stopRehearsal()
        passage = hole ?? Qt.rect(0, 0, 0, 0)
        layer.output = surface.Screen.name
        owner = surface
        show()
        requestActivate()
        pop.restart()
    }
    // Closes it before the work, which may need the keyboard.
    function choose(action) {
        const from = owner
        close()
        chosen(from)
        action()
    }
    // All of the monitor but the passage.
    function around(hole) {
        return [Qt.rect(0, 0, width, hole.y), Qt.rect(0, hole.y + hole.height, width, height - hole.y - hole.height),
            Qt.rect(0, hole.y, hole.x, hole.height), Qt.rect(hole.x + hole.width, hole.y, width - hole.x - hole.width, hole.height)]
            .filter(area => area.width > 0 && area.height > 0)
    }

    flags: Qt.FramelessWindowHint
    color: "transparent"
    visible: false
    onVisibleChanged: {
        if (!visible) {
            const from = owner
            owner = null
            left(from)
        }
    }
    // As when a window of the system asks for a password.
    onActiveChanged: {
        if (!active && !stays) {
            close()
        }
    }
    onStaysChanged: {
        if (!stays && visible) {
            requestActivate()
        }
    }

    FocusKeeper { window: root }
    LayerSurface {
        id: layer

        window: root
        output: ""
        role: "dock"
        layer: LayerSurface.Overlay
        edges: Qt.TopEdge | Qt.BottomEdge | Qt.LeftEdge | Qt.RightEdge
        keyboard: LayerSurface.Always
    }
    WindowShape {
        window: root
        input: root.around(root.passage)
        glass: root.glass
        radius: root.radius
        blurred: Theme.effectiveGlass > 0
    }
    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.AllButtons
        onPressed: root.close()
    }
    PopAnimation {
        id: pop

        target: root.panel
    }
}
