import QtQuick
import org.kde.layershell as LayerShell
import Orla
import Orla.Glass

Window {
    id: root

    required property bool fillVisible
    readonly property shellLayout shell: ShellGeometry.islands(Screen.width, Screen.height)

    visible: true
    color: "transparent"
    width: shell.dock.width
    height: shell.dock.height
    title: "orla-proof-dock"
    LayerShell.Window.scope: "orla-proof-dock"
    LayerShell.Window.layer: LayerShell.Window.LayerTop
    LayerShell.Window.anchors: LayerShell.Window.AnchorBottom
    LayerShell.Window.margins.bottom: shell.dockEdgeMargin
    LayerShell.Window.exclusionZone: shell.dockZone
    LayerShell.Window.keyboardInteractivity: LayerShell.Window.KeyboardInteractivityNone

    BlurBehind {
        window: root
        shapes: [Qt.rect(0, 0, root.width, root.height)]
        radius: Theme.dockRadius
        enabled: Theme.effectiveGlass > 0
    }
    GlassFrame {
        anchors.fill: parent
        radius: Theme.dockRadius
        fillVisible: root.fillVisible
    }
}
