import QtQuick
import Orla
import Orla.Services
import Orla.Shell
import Orla.Surfaces

// Shows for a moment the volume, the microphone or the brightness, over everything: showOsd() of
// design/orla-aparelhos.js.
Window {
    id: root

    required property string output
    required property screenLayout metrics
    // Of something that is already there and stays.
    property int below: 0
    // "volume", "microphone" or "brightness", and the monitor of the last one.
    property string kind: ""
    property string light: ""

    readonly property alias layerSurface: surface

    function present(what, monitor) {
        surface.stopRehearsal()
        kind = what
        light = monitor
        if (!visible) {
            show()
            rise.restart()
        }
        end.restart()
        content.Accessible.announce(content.Accessible.name, Accessible.Polite)
    }

    title: qsTr("Volume and brightness")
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
        thickness: content.height + content.gap + Theme.shadowRoom
    }
    WindowShape {
        window: root
        input: []
        glass: [Qt.rect(content.x, content.y, content.width, content.height)]
        radius: Theme.meterRadius
        blurred: Theme.effectiveGlass > 0
    }
    Timer {
        id: end

        interval: Theme.meterDuration
        onTriggered: root.hide()
    }
    NumberAnimation {
        id: rise

        target: content
        property: "opacity"
        from: Theme.motionEnabled ? 0 : 1
        to: 1
        duration: Theme.popDuration
    }
    MeterContent {
        id: content

        readonly property int gap: root.metrics.insetBottom + (Overview.open ? Theme.overviewMessageGap : Theme.messageGap) + root.below

        x: Math.round((root.width - width) / 2)
        y: root.height - height - gap
        symbol: root.kind === "brightness" ? "sun"
            : root.kind === "microphone" ? (value > 0 ? SoundNames.input(Sound.input.kind) : "micOff") : SoundNames.volume(Sound.output)
        text: {
            if (root.kind === "brightness") {
                return value < 0 ? qsTr("No brightness to change") : qsTr("Brightness")
            }
            if (!Sound.available) {
                return qsTr("Sound is not available")
            }
            if (root.kind === "microphone") {
                return value < 0 ? qsTr("No microphone") : Sound.inputMuted ? qsTr("Microphone off") : qsTr("Microphone on")
            }
            return value < 0 ? qsTr("No sound output") : Sound.output.name
        }
        limit: root.kind === "volume" ? Sound.volumeLimit : 100
        value: {
            if (root.kind === "brightness") {
                return Brightness.count > 0 ? Brightness.of(root.light) : -1
            }
            if (root.kind === "microphone") {
                return Sound.input.id === "" ? -1 : Sound.inputMuted ? 0 : Sound.inputVolume
            }
            return Sound.output.id === "" ? -1 : Sound.muted ? 0 : Sound.volume
        }
    }
}
