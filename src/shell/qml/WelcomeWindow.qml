import QtQuick
import Orla
import Orla.Services
import Orla.Shell
import Orla.Surfaces

// The welcome, over all of one monitor.
Window {
    id: root

    required property string output
    // The desktop was already in use.
    property alias returning: content.returning
    // Something that it asked for is over it.
    property bool waits: false

    // The person came to the end, or wants no more.
    signal finished()
    signal closed()

    function take(shortcut) {
        return visible && content.take(shortcut)
    }

    title: qsTr("Welcome")
    flags: Qt.FramelessWindowHint
    color: "transparent"
    visible: false
    // The compositor closes it when its monitor goes away. It goes on in the other one.
    onVisibleChanged: {
        if (!visible) {
            again.restart()
        }
    }
    onWaitsChanged: {
        if (!waits && visible) {
            requestActivate()
        }
    }

    Timer {
        id: again

        interval: 250
        running: true
        triggeredOnStart: true
        repeat: !root.visible
        onTriggered: {
            if (!root.visible && surface.ready && root.output !== "") {
                root.show()
                root.requestActivate()
            }
        }
    }
    FocusKeeper { window: root }
    LayerSurface {
        id: surface

        window: root
        output: root.output
        role: "dock"
        layer: LayerSurface.Overlay
        edges: Qt.TopEdge | Qt.BottomEdge | Qt.LeftEdge | Qt.RightEdge
        // The desktop can already be used while the sea goes away.
        keyboard: content.leaving ? LayerSurface.Never : LayerSurface.Always
    }
    WindowShape {
        window: root
        input: content.leaving ? [] : [Qt.rect(0, 0, root.width, root.height)]
        glass: []
        radius: 0
        blurred: false
    }
    WelcomeContent {
        id: content

        anchors.fill: parent
        focus: true
        offersNetwork: Network.available && Network.hasWifi && !Network.blocked && Network.cable !== "connected"
        onFinished: root.finished()
        onClosed: root.closed()
    }
}
