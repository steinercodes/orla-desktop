import QtQuick
import Orla
import Orla.Shell
import Orla.Surfaces

// Asks what goes in the space beside a window that was just placed. It has the keyboard until something is chosen, and
// goes away as soon as the person does anything else.
Window {
    id: root

    required property screenPart place
    // The chosen window gets the keyboard from the compositor. To also give it back to the one of before would be a race.
    property bool answered: false
    readonly property alias layerSurface: surface

    title: qsTr("Fill this space")
    color: "transparent"
    flags: Qt.FramelessWindowHint
    visible: false
    onPlaceChanged: {
        surface.stopRehearsal()
        const leaves = visible && place.output === ""
        if (surface.output !== place.output) {
            hide()
        }
        if (leaves && !answered) {
            Shell.returnKeyboard()
        }
        answered = false
        if (place.output === "") {
            return
        }
        surface.output = place.output
        content.x = place.area.x
        content.y = place.area.y
        content.width = place.area.width
        content.height = place.area.height
        show()
        requestActivate()
        content.clearMark()
        appear.restart()
    }
    onActiveChanged: {
        if (!active) {
            WindowPlaces.dismiss()
        }
    }

    LayerSurface {
        id: surface

        window: root
        output: ""
        role: "dock"
        layer: LayerSurface.Above
        edges: Qt.TopEdge | Qt.BottomEdge | Qt.LeftEdge | Qt.RightEdge
        keyboard: LayerSurface.OnDemand
    }
    WindowShape {
        window: root
        input: [Qt.rect(content.x, content.y, content.width, content.height)]
        glass: input
        radius: Theme.windowRadius
        blurred: Theme.effectiveGlass > 0
    }
    OfferContent {
        id: content

        focus: true
        windows: WindowPlaces.offeredWindows.map(id => ({ id: id, title: Shell.window(id).title, entry: Shell.applicationOf(id) }))
        onChosen: window => {
            root.answered = true
            WindowPlaces.fill(window)
        }
        onDismissed: WindowPlaces.dismiss()
        Keys.onEscapePressed: WindowPlaces.dismiss()
    }
    NumberAnimation {
        id: appear

        target: content
        property: "opacity"
        from: Theme.motionEnabled ? 0 : 1
        to: 1
        duration: Theme.offerDuration
        easing.type: Easing.BezierSpline
        easing.bezierCurve: Theme.standardCurve
    }
}
