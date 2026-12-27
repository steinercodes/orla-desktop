import QtQuick
import Orla
import Orla.Shell
import Orla.Surfaces

// A short text for a moment, above everything: .flash of design/orla-kit.css.
Window {
    id: root

    required property string output
    required property screenLayout metrics
    // Of something that is already there and stays.
    property int below: 0
    readonly property alias layerSurface: surface

    function say(text) {
        surface.stopRehearsal()
        label.text = text
        show()
        label.Accessible.announce(text, Accessible.Polite)
        // A longer text stays longer, so that there is time to read it.
        end.interval = Math.max(1700, text.length * 70)
        end.restart()
    }

    title: qsTr("Message")
    color: "transparent"
    flags: Qt.FramelessWindowHint
    visible: false

    LayerSurface {
        id: surface

        window: root
        output: root.output
        role: "dock"
        layer: LayerSurface.Overlay
        edges: Qt.LeftEdge | Qt.RightEdge | Qt.BottomEdge
        thickness: box.height + box.gap + Theme.shadowRoom
    }
    WindowShape {
        window: root
        input: []
        glass: [Qt.rect(box.x, box.y, box.width, box.height)]
        radius: Theme.messageRadius
        blurred: Theme.effectiveGlass > 0
    }
    Timer {
        id: end

        onTriggered: root.hide()
    }
    Glass {
        id: box

        readonly property int gap: root.metrics.insetBottom + (Overview.open ? Theme.overviewMessageGap : Theme.messageGap) + root.below

        x: Math.round((root.width - width) / 2)
        y: root.height - height - gap
        width: Math.min(root.width - 2 * Theme.screenMargin, Math.ceil(label.implicitWidth) + 2 * Theme.messagePadding)
        height: Math.round(label.implicitHeight) + 2 * Theme.messageVerticalPadding
        radius: Theme.messageRadius
        density: Theme.menuDensity

        Label {
            id: label

            anchors.centerIn: parent
            width: parent.width - 2 * Theme.messagePadding
            weight: 550
            horizontalAlignment: Text.AlignHCenter
            elide: Text.ElideRight
            Accessible.role: Accessible.AlertMessage
        }
    }
}
