import QtQuick
import org.kde.layershell as LayerShell
import Orla.LayerSurfaces

Window {
    id: root

    readonly property shellLayout shell: ShellGeometry.islands(Screen.width, Screen.height)
    property int clickCount: 0

    signal panelRequested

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

    Rectangle {
        anchors.fill: parent
        radius: 22
        color: "#e8eef0"

        TapHandler {
            onTapped: root.clickCount += 1
        }

        Text {
            anchors.left: parent.left
            anchors.leftMargin: 24
            anchors.verticalCenter: parent.verticalCenter
            color: "#10262b"
            font.pixelSize: 14
            text: qsTr("Cliques na dock: %1").arg(root.clickCount)
        }
        ProofButton {
            anchors.right: parent.right
            anchors.rightMargin: 24
            anchors.verticalCenter: parent.verticalCenter
            text: qsTr("Abrir painel")
            onClicked: root.panelRequested()
        }
    }
}
