import QtQuick
import QtQuick.Templates as T
import org.kde.layershell as LayerShell

// Launcher stand-in: takes the keyboard while open and gives it back on Escape.
Window {
    id: root

    width: 420
    height: 140
    color: "transparent"
    title: "orla-proof-panel"
    LayerShell.Window.scope: "orla-proof-panel"
    LayerShell.Window.layer: LayerShell.Window.LayerTop
    LayerShell.Window.anchors: LayerShell.Window.AnchorBottom
    LayerShell.Window.margins.bottom: 8
    LayerShell.Window.exclusionZone: 0
    LayerShell.Window.keyboardInteractivity: LayerShell.Window.KeyboardInteractivityOnDemand

    onVisibleChanged: {
        if (visible) {
            input.clear();
            input.forceActiveFocus();
        }
    }

    Rectangle {
        anchors.fill: parent
        radius: 16
        color: "#e8eef0"

        Text {
            x: 20
            y: 20
            color: "#10262b"
            font.pixelSize: 14
            text: qsTr("Digite aqui e feche com Esc")
        }
        T.TextField {
            id: input

            x: 20
            y: 60
            width: parent.width - 40
            height: 44
            leftPadding: 12
            color: "#10262b"
            font.pixelSize: 16
            verticalAlignment: TextInput.AlignVCenter
            Accessible.name: qsTr("Campo do painel")
            Keys.onEscapePressed: root.hide()

            background: Rectangle {
                radius: 8
                color: "#ffffff"
                border.width: input.activeFocus ? 2 : 1
                border.color: input.activeFocus ? "#2f74ba" : "#9aa8ad"
            }
        }
    }
}
