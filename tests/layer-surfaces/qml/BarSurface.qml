pragma ComponentBehavior: Bound

import QtQuick
import org.kde.layershell as LayerShell
import Orla.LayerSurfaces

// One full-width surface; only the three islands accept input.
Window {
    id: root

    readonly property shellLayout shell: ShellGeometry.islands(root.width, Screen.height)
    property int clickCount: 0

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

    InputRegion {
        window: root
        rects: [root.shell.leftIsland, root.shell.middleIsland, root.shell.rightIsland]
    }

    component Island: Rectangle {
        id: island

        required property rect area
        property alias text: label.text

        x: area.x
        y: area.y
        width: area.width
        height: area.height
        radius: 13
        color: "#e8eef0"

        Text {
            id: label

            anchors.centerIn: parent
            color: "#10262b"
            font.pixelSize: 14
        }
        TapHandler {
            onTapped: root.clickCount += 1
        }
    }

    Island {
        area: root.shell.leftIsland
        text: qsTr("Ilha esquerda")
    }
    Island {
        area: root.shell.middleIsland
        text: qsTr("Cliques: %1").arg(root.clickCount)
    }
    Island {
        area: root.shell.rightIsland
        text: qsTr("Ilha direita")
    }
}
