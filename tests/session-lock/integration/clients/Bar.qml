import QtQuick
import org.kde.layershell as LayerShell

// A shell surface in the highest layer, as the Orla bar and its notices would be.
Window {
    width: 1440
    height: 60
    visible: true
    color: "#ff00ff"
    LayerShell.Window.layer: LayerShell.Window.LayerOverlay
    LayerShell.Window.anchors: LayerShell.Window.AnchorTop | LayerShell.Window.AnchorLeft | LayerShell.Window.AnchorRight

    MouseArea {
        anchors.fill: parent
        onPressed: console.log("CLICK")
    }
    Component.onCompleted: console.log("READY")
}
