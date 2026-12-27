import QtQuick
import org.kde.layershell as LayerShell

Window {
    id: root

    required property url source
    required property bool tiled

    visible: true
    color: "#0f3038" // .wall in design/orla-kit.css
    title: "orla-proof-background"
    LayerShell.Window.scope: "orla-proof-background"
    LayerShell.Window.layer: LayerShell.Window.LayerBackground
    LayerShell.Window.anchors: LayerShell.Window.AnchorTop | LayerShell.Window.AnchorBottom
        | LayerShell.Window.AnchorLeft | LayerShell.Window.AnchorRight
    LayerShell.Window.exclusionZone: -1
    LayerShell.Window.keyboardInteractivity: LayerShell.Window.KeyboardInteractivityNone

    Image {
        anchors.fill: parent
        source: root.source
        fillMode: root.tiled ? Image.Tile : Image.PreserveAspectCrop
        smooth: !root.tiled
        mipmap: !root.tiled
    }
}
