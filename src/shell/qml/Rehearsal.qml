import QtQml
import QtQuick
import Orla.Surfaces

// Prepares the windows of the shell before a person opens them, one after the other: LayerSurface.rehearse().
QtObject {
    id: root

    // Of those that have none yet.
    required property string output
    // Nothing waits any more. New monitors bring new windows.
    readonly property bool finished: output !== "" && !wait.running && current === null
    property LayerSurface current: null
    property var waiting: []

    function add(surfaces) {
        waiting = [...waiting, ...surfaces]
        goOn()
    }
    function goOn() {
        if (output !== "" && current === null && waiting.length > 0) {
            wait.start()
        }
    }

    onOutputChanged: goOn()
    // It may go away with its monitor, before it is done.
    onCurrentChanged: {
        if (current === null) {
            Qt.callLater(goOn)
        }
    }

    // The others get their turn in between.
    property Timer wait: Timer {
        interval: 16
        onTriggered: {
            // One of a monitor that went away is no longer there.
            const surface = root.waiting.find(one => one !== null) ?? null
            root.waiting = root.waiting.slice(root.waiting.indexOf(surface) + 1)
            root.current = surface
            if (root.current !== null) {
                root.current.rehearse(root.output)
            } else {
                root.goOn()
            }
        }
    }
    property Connections watch: Connections {
        target: root.current
        function onRehearsed() {
            root.current = null
            root.goOn()
        }
    }
}
