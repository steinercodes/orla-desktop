import QtQuick
import Orla
import Orla.Shell
import Orla.Surfaces

// Where the dragged window goes when it is dropped now: [data-snap] of design/Main.dc.html. It is under all windows, and
// the script of KWin lifts it to just behind the dragged one.
Window {
    id: root

    required property screenPart place
    readonly property alias layerSurface: surface

    title: qsTr("Preview")
    color: "transparent"
    flags: Qt.FramelessWindowHint
    visible: false
    onPlaceChanged: {
        surface.stopRehearsal()
        if (place.output === "") {
            hide()
            return
        }
        if (surface.output !== place.output) {
            hide()
            surface.output = place.output
        }
        // Only from one place to another, as in the prototype.
        box.moves = visible
        box.x = place.area.x
        box.y = place.area.y
        box.width = place.area.width
        box.height = place.area.height
        show()
    }

    component Move: NumberAnimation {
        duration: Theme.previewDuration
        easing.type: Easing.BezierSpline
        easing.bezierCurve: Theme.standardCurve
    }

    LayerSurface {
        id: surface

        window: root
        output: ""
        // KWin makes it a window of this type, which is how the script finds it.
        role: "utility"
        layer: LayerSurface.Below
        edges: Qt.TopEdge | Qt.BottomEdge | Qt.LeftEdge | Qt.RightEdge
    }
    WindowShape {
        window: root
        input: []
        glass: [Qt.rect(box.x, box.y, box.width, box.height)]
        radius: Theme.previewRadius
        blurred: Theme.effectiveGlass > 0
    }
    Glass {
        id: box

        property bool moves: false

        radius: Theme.previewRadius

        Behavior on x {
            enabled: box.moves
            Move {}
        }
        Behavior on y {
            enabled: box.moves
            Move {}
        }
        Behavior on width {
            enabled: box.moves
            Move {}
        }
        Behavior on height {
            enabled: box.moves
            Move {}
        }
    }
}
