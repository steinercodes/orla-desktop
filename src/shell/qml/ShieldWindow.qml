import QtQuick
import Orla.Shell
import Orla.Surfaces

// Over a monitor while a menu or a panel is open on another one, so that a click here closes it too. It draws nothing.
Window {
    id: root

    required property string output
    // Each with its "output".
    required property var guarded

    title: qsTr("Menu")
    color: "transparent"
    flags: Qt.FramelessWindowHint
    visible: surface.ready && guarded.some(window => window.visible && !window.layerSurface.rehearsing && window.output !== output)

    LayerSurface {
        id: surface

        window: root
        output: root.output
        role: "dock"
        layer: LayerSurface.Overlay
        edges: Qt.TopEdge | Qt.BottomEdge | Qt.LeftEdge | Qt.RightEdge
    }
    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.AllButtons
        // The last one that opened may be over another.
        onPressed: root.guarded.find(window => window.visible)?.close()
    }
}
