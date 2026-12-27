import QtQuick
import Orla
import Orla.Files
import Orla.Services
import Orla.Shell
import Orla.Surfaces

// The menu of applications, over the whole monitor.
Window {
    id: root

    required property string output
    required property MenuWindow menu
    required property MenuLists lists
    required property FileWorks works

    readonly property alias layerSurface: surface

    function toggle() {
        surface.stopRehearsal()
        if (visible) {
            hide()
        } else if (surface.ready) {
            content.reset()
            refresh()
            settling.restart()
            show()
            requestActivate()
            Shell.lookForNewApplications()
        }
    }
    function refresh() {
        content.favorites = Shell.favorites()
        content.applications = Shell.applications(content.search)
    }

    title: qsTr("Applications menu")
    color: "transparent"
    flags: Qt.FramelessWindowHint
    visible: false
    // The applications stay there, so that it opens at once. What changes until then is put right when it does.
    onVisibleChanged: {
        if (!visible) {
            Qt.callLater(refresh)
        }
    }

    FocusKeeper { window: root }
    // The application under the pointer is already lifted when the menu opens. The person did not go there, and a graphics
    // card that was asleep has enough to do with the menu itself.
    Timer {
        id: settling

        interval: Theme.popDuration
    }
    LayerSurface {
        id: surface

        window: root
        output: root.output
        role: "dock"
        layer: LayerSurface.Overlay
        edges: Qt.TopEdge | Qt.BottomEdge | Qt.LeftEdge | Qt.RightEdge
        keyboard: LayerSurface.Always
    }
    WindowShape {
        window: root
        input: [Qt.rect(0, 0, root.width, root.height)]
        glass: input
        radius: 0
        blurred: Theme.effectiveGlass > 0
    }
    // .lp: everything behind goes dark, and a click there closes the menu.
    Rectangle {
        anchors.fill: parent
        color: Theme.veil

        MouseArea {
            anchors.fill: parent
            acceptedButtons: Qt.AllButtons
            onClicked: root.hide()
        }
    }
    // As it was made for the window of the files, but only the first ones, which are the nearest to the folder.
    FileSearch {
        id: finder

        folder: Places.home
        text: root.visible ? content.search : ""
        limit: Theme.launcherFiles
    }
    LauncherContent {
        id: content

        // padding: 52px 12px 12px.
        readonly property int room: root.height - Theme.launcherTopMargin - Theme.launcherMargin

        maximumHeight: Math.min(Theme.launcherHeight, room)
        width: Math.min(implicitWidth, root.width - 2 * Theme.launcherMargin)
        height: implicitHeight
        x: Math.round((root.width - width) / 2)
        y: Math.round(Theme.launcherTopMargin + (room - height) / 2)
        focus: true
        away: !root.visible
        lively: !settling.running
        favorites: []
        applications: []
        onSearchChanged: root.refresh()
        files: finder.first
        looking: finder.loading
        onFileOpened: entry => {
            root.works.open([entry], root)
            root.hide()
        }
        onFileMenuRequested: (entry, point) => root.menu.openAt(root, content.mapToItem(null, point),
            root.works.ofFound(entry, root, () => root.hide()), "", null)
        onOpened: entry => {
            Shell.open(entry, root)
            root.hide()
        }
        onMenuRequested: (entry, point) => root.menu.openAt(root, content.mapToItem(null, point),
            root.lists.ofEntry(entry, root, () => root.hide()), "", null)
        onSettingsRequested: section => {
            Shell.openSettings(section, root)
            root.hide()
        }
        onLockRequested: {
            root.hide()
            ScreenLock.lock()
        }
        onRestartRequested: {
            root.hide()
            Departure.begin(PowerActions.Restart)
        }
        onTurnOffRequested: {
            root.hide()
            Departure.begin(PowerActions.TurnOff)
        }
        onLeaveRequested: {
            root.hide()
            Shell.leave()
        }
        Keys.onEscapePressed: root.hide()

        Connections {
            target: Shell
            enabled: root.visible
            function onApplicationsChanged() { root.refresh() }
        }
        Connections {
            target: surface
            function onRehearsingChanged() {
                if (surface.rehearsing) {
                    root.refresh()
                }
            }
        }
    }
}
