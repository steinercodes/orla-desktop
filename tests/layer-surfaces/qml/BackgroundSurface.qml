import QtQuick
import org.kde.layershell as LayerShell

// Wallpaper stand-in. Counts clicks so pass-through from the bar and dock is visible.
Window {
    id: root

    property int clickCount: 0

    visible: true
    color: "#1c5a66"
    title: "orla-proof-background"
    LayerShell.Window.scope: "orla-proof-background"
    LayerShell.Window.layer: LayerShell.Window.LayerBackground
    LayerShell.Window.anchors: LayerShell.Window.AnchorTop | LayerShell.Window.AnchorBottom
        | LayerShell.Window.AnchorLeft | LayerShell.Window.AnchorRight
    LayerShell.Window.exclusionZone: -1
    LayerShell.Window.keyboardInteractivity: LayerShell.Window.KeyboardInteractivityNone

    TapHandler {
        onTapped: root.clickCount += 1
    }

    Text {
        anchors.centerIn: parent
        color: "#ffffff"
        font.pixelSize: 22
        text: qsTr("Cliques no fundo: %1").arg(root.clickCount)
    }
}
