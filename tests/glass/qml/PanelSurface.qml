import QtQuick
import org.kde.layershell as LayerShell
import Orla
import Orla.Glass

// Panel with the states under test, for repeated creation and for manual use.
Window {
    id: root

    required property bool fillVisible
    required property Main settings
    readonly property int panelRadius: 20 // .panel in design/orla-kit.css

    width: 376 // Quick panel width in design/Main.dc.html
    height: column.height + 2 * column.y
    color: "transparent"
    title: "orla-proof-panel"
    LayerShell.Window.scope: "orla-proof-panel"
    LayerShell.Window.layer: LayerShell.Window.LayerTop
    LayerShell.Window.anchors: LayerShell.Window.AnchorTop | LayerShell.Window.AnchorRight
    LayerShell.Window.margins.top: 8
    LayerShell.Window.margins.right: 8
    LayerShell.Window.exclusionZone: 0
    LayerShell.Window.keyboardInteractivity: LayerShell.Window.KeyboardInteractivityOnDemand

    BlurBehind {
        window: root
        shapes: [Qt.rect(0, 0, root.width, root.height)]
        radius: root.panelRadius
        enabled: Theme.effectiveGlass > 0
    }
    GlassFrame {
        anchors.fill: parent
        radius: root.panelRadius
        fillVisible: root.fillVisible
    }

    Column {
        id: column

        x: 12
        y: 12
        width: parent.width - 2 * x
        spacing: 8
        visible: root.fillVisible

        StateToggle {
            width: parent.width
            text: qsTr("Vidro")
            checked: root.settings.glassAmount > 0
            onToggled: root.settings.glassAmount = checked ? 62 : 0
        }
        StateToggle {
            width: parent.width
            text: qsTr("Tema escuro")
            checked: root.settings.dark
            onToggled: root.settings.dark = checked
        }
        StateToggle {
            width: parent.width
            text: qsTr("Modo de economia")
            checked: root.settings.powerSaving
            onToggled: root.settings.powerSaving = checked
        }
        StateToggle {
            width: parent.width
            text: qsTr("Alto contraste")
            checked: root.settings.highContrast
            onToggled: root.settings.highContrast = checked
        }
    }
}
