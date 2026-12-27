pragma ComponentBehavior: Bound

import QtQuick
import org.kde.layershell as LayerShell
import Orla
import Orla.Glass

Window {
    id: root

    required property bool fillVisible
    readonly property shellLayout shell: ShellGeometry.islands(root.width, Screen.height)
    readonly property list<rect> islands: [shell.leftIsland, shell.middleIsland, shell.rightIsland]

    visible: true
    color: "transparent"
    height: shell.barHeight
    title: "orla-proof-bar"
    LayerShell.Window.scope: "orla-proof-bar"
    LayerShell.Window.layer: LayerShell.Window.LayerTop
    LayerShell.Window.anchors: LayerShell.Window.AnchorTop | LayerShell.Window.AnchorLeft
        | LayerShell.Window.AnchorRight
    LayerShell.Window.exclusionZone: shell.barZone
    LayerShell.Window.keyboardInteractivity: LayerShell.Window.KeyboardInteractivityNone

    BlurBehind {
        window: root
        shapes: [root.shell.leftIsland, root.shell.middleIsland, root.shell.rightIsland]
        radius: Theme.islandRadius
        enabled: Theme.effectiveGlass > 0
    }

    Repeater {
        model: root.islands
        delegate: GlassFrame {
            required property rect modelData

            x: modelData.x
            y: modelData.y
            width: modelData.width
            height: modelData.height
            radius: Theme.islandRadius
            fillVisible: root.fillVisible
        }
    }
}
