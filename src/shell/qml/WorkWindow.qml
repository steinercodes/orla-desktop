import QtQuick
import Orla
import Orla.Files
import Orla.Shell
import Orla.Surfaces

// What the shell does with files, when it takes long: how much of it is done, and a way to end it. The prototype has no
// long work, so this is what it has for a value that changes: .osd of design/orla-kit.css.
Window {
    id: root

    required property string output
    required property screenLayout metrics
    // It waits for an answer of the person.
    property bool waits: false
    readonly property bool wanted: surface.ready && FileOperations.busy && !waits
    readonly property int taken: visible ? content.height + Theme.messageGap : 0

    title: qsTr("Work with files")
    color: "transparent"
    flags: Qt.FramelessWindowHint
    visible: wanted
    onVisibleChanged: {
        if (visible) {
            content.Accessible.announce(Errands.task, Accessible.Polite)
        }
    }

    LayerSurface {
        id: surface

        window: root
        output: root.output
        role: "dock"
        layer: LayerSurface.Overlay
        edges: Qt.LeftEdge | Qt.RightEdge | Qt.BottomEdge
        thickness: content.height + content.gap + Theme.shadowRoom
    }
    WindowReturn { window: root; wanted: root.wanted }
    WindowShape {
        window: root
        input: glass
        glass: [Qt.rect(content.x, content.y, content.width, content.height)]
        radius: Theme.meterRadius
        blurred: Theme.effectiveGlass > 0
    }
    MeterContent {
        id: content

        readonly property int gap: root.metrics.insetBottom + (Overview.open ? Theme.overviewMessageGap : Theme.messageGap)

        x: Math.round((root.width - width) / 2)
        y: root.height - height - gap
        symbol: "folder"
        text: Errands.task
        value: Math.floor(100 * FileOperations.progress)
        unit: "%"
        stop: qsTr("Cancel")
        onStopped: FileOperations.cancel()
    }
}
