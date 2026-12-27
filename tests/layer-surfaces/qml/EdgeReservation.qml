import QtQuick
import org.kde.layershell as LayerShell
import Orla.LayerSurfaces

// Invisible strip that reserves the side gap of maximized windows and never takes input.
// LayerBottom is arranged after LayerTop, so it cannot shift the bar.
Window {
    id: root

    required property int edge
    readonly property shellLayout shell: ShellGeometry.islands(Screen.width, Screen.height)

    visible: true
    color: "transparent"
    flags: Qt.WindowTransparentForInput
    width: shell.sideZone
    title: "orla-proof-edge"
    LayerShell.Window.scope: "orla-proof-edge"
    LayerShell.Window.layer: LayerShell.Window.LayerBottom
    LayerShell.Window.anchors: edge | LayerShell.Window.AnchorTop | LayerShell.Window.AnchorBottom
    LayerShell.Window.exclusionZone: shell.sideZone
    LayerShell.Window.keyboardInteractivity: LayerShell.Window.KeyboardInteractivityNone
}
