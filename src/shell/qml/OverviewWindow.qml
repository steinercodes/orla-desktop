import QtQuick
import Orla
import Orla.Settings
import Orla.Shell
import Orla.Surfaces

// The overview of a monitor: over the windows and beside the bar and the dock, which stay in use.
Window {
    id: root

    required property string output
    // In the coordinates of all monitors together.
    required property rect geometry
    required property screenLayout metrics
    required property OverviewDrag drag
    required property MenuWindow menu
    required property MenuLists lists
    // Where the bar and the dock take the pointer.
    property list<rect> taken: []
    readonly property alias layerSurface: surface

    // The desktop whose name the person wants to change, from the menu of the bar.
    function rename(desktop) {
        renamedLater = desktop
        Overview.show()
        beginName()
    }
    function beginName() {
        if (visible && renamedLater !== "") {
            content.edited = renamedLater
            renamedLater = ""
        }
    }
    property string renamedLater: ""

    // It is here, and the keyboard is not yet.
    property bool begins: false
    readonly property string windowInUse: Shell.activeWindow.id
    onWindowInUseChanged: {
        if (begins && windowInUse !== "") {
            content.reset(windowInUse)
        }
    }
    onActiveChanged: begins = begins && !active

    title: qsTr("Overview")
    color: "transparent"
    flags: Qt.FramelessWindowHint
    visible: surface.ready && !surface.rehearsing && Overview.open
    onVisibleChanged: {
        begins = visible && !active
        if (visible) {
            content.reset(Shell.activeWindow.id)
            content.appear()
            beginName()
        } else {
            content.drop("")
            content.acceptName()
        }
    }
    Component.onDestruction: Overview.setPlaces(output, {})

    OverviewScreen {
        id: screen

        shell: Shell
        output: root.output
        geometry: root.geometry
        metrics: root.metrics
        active: Overview.requested
        onChanged: Overview.setPlaces(output, places())
    }
    FocusKeeper { window: root }
    LayerSurface {
        id: surface

        window: root
        output: root.output
        role: "dock"
        layer: LayerSurface.Above
        edges: Qt.TopEdge | Qt.BottomEdge | Qt.LeftEdge | Qt.RightEdge
        keyboard: LayerSurface.Always
    }
    WindowShape {
        window: root
        input: [Qt.rect(0, 0, root.width, root.height)]
        holes: root.taken
        glass: content.areas
        radius: Theme.islandRadius
        blurred: Theme.effectiveGlass > 0
    }
    OverviewContent {
        id: content

        anchors.fill: parent
        focus: true
        windows: screen.windows
        windowCount: screen.windowCount
        desktops: screen.desktops
        room: screen.room
        miniature: screen.miniature
        windowsTop: screen.windowsTop
        drag: root.drag
        output: root.output
        origin: Qt.point(root.geometry.x, root.geometry.y)
        arranges: WindowPlaces.available
        wallpaperOf: desktop => Wallpapers.ofDesktop(desktop)
        onClosed: {
            Overview.hide()
            Shell.returnKeyboard()
        }
        onWindowChosen: window => Shell.activate(window)
        onWindowClosed: window => Shell.close([window])
        onWindowMenuRequested: (window, point) => root.menu.openAt(root, point, root.lists.ofWindow(Shell.window(window)), "", content.Window.activeFocusItem)
        onWindowDragged: (window, middle) => Overview.drag(window, middle)
        onWindowDropped: (window, desktop) => {
            const goes = desktop === "new" || (desktop !== "" && desktop !== Shell.currentDesktop)
            if (desktop === "new") {
                Shell.sendToNew(window)
            } else if (goes) {
                Shell.moveTo(window, desktop)
            }
            if (goes) {
                Shell.message(qsTr("Window moved"))
            }
            Overview.drop(goes)
        }
        onDesktopChosen: desktop => Shell.activateDesktop(desktop)
        onDesktopAdded: Shell.addDesktopBehind()
        onDesktopRemoved: desktop => Shell.removeDesktop(desktop)
        onDesktopRenamed: (desktop, name) => Commands.RenameDesktop(desktop, name)
        onDesktopMenuRequested: (desktop, point) => root.menu.openAt(root, point, root.lists.ofDesktop(desktop), "", content.Window.activeFocusItem)
        onArranged: kind => {
            WindowPlaces.arrange(kind, root.output)
            Overview.hide()
            Shell.returnKeyboard()
        }
        onAllClosed: Shell.close(screen.windowIds())
    }
}
