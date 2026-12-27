import QtQuick
import Orla
import Orla.Settings
import Orla.Surfaces

// The window of an application of Orla. The compositor draws its frame, and this draws the same glass up to that frame,
// so that both look like one surface, as .win of design/orla-kit.css.
Window {
    id: root

    default property alias content: inside.data
    // With the frame, as the design gives it.
    property size preferredSize: Qt.size(1000, 680)
    // Of .app, whose container queries this follows: below it, the side only has its icons, and some parts leave.
    readonly property bool isNarrow: width + 2 * Theme.frameSide <= 640
    readonly property bool isMedium: width + 2 * Theme.frameSide <= 820
    property bool wasDrawn: false

    // The program was opened, or opened again while it was already there.
    signal requested(arguments: list<string>)

    width: preferredSize.width - 2 * Theme.frameSide
    height: preferredSize.height - Theme.frameTop - Theme.frameSide
    minimumWidth: Theme.minimumWindowWidth - 2 * Theme.frameSide
    minimumHeight: Theme.minimumWindowHeight - Theme.frameTop - Theme.frameSide
    color: "transparent"
    visible: true
    Component.onCompleted: {
        App.add(root)
        requested(App.arguments)
    }
    onSceneGraphInitialized: {
        if (wasDrawn) {
            Theme.drawShapesAgain()
        }
        wasDrawn = true
    }

    AppearanceFollower {}
    FocusKeeper { window: root }
    Binding {
        target: Theme
        property: "blurAvailable"
        value: BlurCapability.available
    }
    WindowGlass {
        window: root
        blurred: Theme.effectiveGlass > 0
    }
    Connections {
        target: App
        enabled: App.front === root
        function onRequested() {
            root.requested(App.arguments)
            // It may have opened another one for it.
            App.bringToFront(App.front)
        }
    }
    Rectangle {
        anchors.fill: parent
        // As the frame, which the compositor draws: .win[data-act=true].
        color: root.active ? Theme.frame : Theme.inactiveFrame
    }
    FocusScope {
        id: inside

        anchors.fill: parent
        focus: true
    }
}
