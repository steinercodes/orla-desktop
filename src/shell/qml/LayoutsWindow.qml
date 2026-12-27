import QtQuick
import Orla
import Orla.Shell
import Orla.Surfaces

// The panel of layouts, below the button of a window that maximizes it. It opens while the pointer rests there, and only
// takes the keyboard when the button was pressed. hub() of design/Main.dc.html.
Window {
    id: root

    property string subject: ""
    readonly property windowInfo target: Shell.windows.find(window => window.id === subject) ?? Shell.window("")

    readonly property alias layerSurface: surface

    // "spot" is the middle of the lower edge of the button, on its monitor.
    function openFor(window, spot, keyboard) {
        if (spot.output === "") {
            return
        }
        surface.stopRehearsal()
        const already = visible && subject === window && surface.output === spot.output
        leaving.stop()
        if (!already) {
            hide()
        }
        subject = window
        if (keyboard) {
            surface.keyboard = LayerSurface.Always
        }
        surface.output = spot.output
        content.spot = Qt.point(spot.area.x, spot.area.y)
        show()
        if (keyboard) {
            requestActivate()
            content.focusFirst()
        }
        if (!already) {
            appear.restart()
        }
    }
    // The frame says so on another way than the pointer, which may already be in the panel.
    function leave() {
        if (!hover.hovered) {
            leaving.start()
        }
    }

    title: qsTr("Organize the window")
    color: "transparent"
    flags: Qt.FramelessWindowHint
    visible: false
    onVisibleChanged: {
        if (!visible) {
            subject = ""
            surface.keyboard = LayerSurface.Never
        }
    }
    onActiveChanged: {
        if (!active) {
            hide()
        }
    }
    onTargetChanged: {
        if (visible && target.id === "") {
            hide()
        }
    }

    LayerSurface {
        id: surface

        window: root
        output: ""
        role: "dock"
        layer: LayerSurface.Overlay
        edges: Qt.TopEdge | Qt.BottomEdge | Qt.LeftEdge | Qt.RightEdge
    }
    // Only the panel takes the pointer, which otherwise would leave the button as soon as this opens.
    WindowShape {
        window: root
        input: [Qt.rect(content.x, content.y, content.width, content.height)]
        glass: input
        radius: Theme.panelRadius
        blurred: Theme.effectiveGlass > 0
    }
    // Long enough to go from the button to the panel.
    Timer {
        id: leaving

        interval: Theme.layoutsLeaveDelay
        onTriggered: root.hide()
    }
    LayoutsContent {
        id: content

        property point spot

        x: Math.round(Math.max(Theme.screenMargin, Math.min(spot.x - width / 2, root.width - width - Theme.screenMargin)))
        y: Math.round(Math.max(Theme.screenMargin, Math.min(spot.y + Theme.layoutsGap, root.height - height - Theme.screenMargin)))
        width: implicitWidth
        height: implicitHeight
        focus: true
        target: root.target
        desktops: Shell.desktops
        transformOrigin: Item.Top
        onFinished: root.hide()
        Keys.onEscapePressed: root.hide()

        HoverHandler {
            id: hover

            onHoveredChanged: {
                if (hovered) {
                    leaving.stop()
                } else {
                    leaving.start()
                }
            }
        }
    }
    PopAnimation {
        id: appear

        target: content
    }
}
