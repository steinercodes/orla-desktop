pragma ComponentBehavior: Bound
import QtQuick
import Orla
import Orla.Files
import Orla.Services
import Orla.Settings
import Orla.Shell
import Orla.Surfaces

// The dock of the primary monitor. It takes the whole edge, with room for the larger icons, all the names and the shadow,
// so that it never changes its size while the pointer moves.
Window {
    id: root

    required property string output
    // In the coordinates of all monitors together.
    required property rect screenArea
    required property screenLayout metrics
    required property MenuWindow menu
    required property MenuLists lists
    required property QuickWindow quick
    required property CalendarWindow calendar
    required property Levels levels
    required property FileWorks works

    readonly property string side: metrics.dockPosition
    // Beside a vertical dock the names need their width, and the shadow as much as the gap.
    readonly property int tipRoom: metrics.vertical ? content.widestTip + 2 * Theme.tipGap : 60
    readonly property int thickness: content.margin + metrics.dockThickness + Math.ceil(metrics.iconSize * Theme.dockMagnification)
        + tipRoom + (metrics.barPosition === side ? metrics.barHeight : 0)
    readonly property point origin: Qt.point(side === "right" ? screenArea.width - width : 0, side === "bottom" ? screenArea.height - height : 0)
    // dockAway of design/Main.dc.html: it only leaves when a window needs its place.
    readonly property int zone: metrics.dockThickness + Theme.dockZoneMargin
    readonly property rect zoneArea: Qt.rect(
        screenArea.x + (side === "right" ? screenArea.width - zone : 0),
        screenArea.y + (side === "bottom" ? screenArea.height - zone : 0),
        metrics.vertical ? zone : screenArea.width, metrics.vertical ? screenArea.height : zone)
    readonly property bool inUse: content.hovered || edge.hovered || call.containsDrag || hasKeyboard || menu.owner === root || quick.owner === root
        || calendar.owner === root || Overview.open
    readonly property bool hasKeyboard: surface.keyboard !== LayerSurface.Never
    // Where it takes the pointer, on the monitor.
    readonly property list<rect> taken: [Qt.rect(content.area.x + origin.x, content.area.y + origin.y, content.area.width, content.area.height)]
    property bool away: false
    // Where the pointer calls it back.
    readonly property rect hotEdge: Qt.rect(
        side === "right" ? width - Theme.dockHotEdge : 0, side === "bottom" ? height - Theme.dockHotEdge : 0,
        metrics.vertical ? Theme.dockHotEdge : width, metrics.vertical ? height : Theme.dockHotEdge)

    function updateAway() {
        away = metrics.dockHides && !inUse && !leaving.running && Shell.isCovered(zoneArea)
    }
    function focusDock() {
        surface.keyboard = LayerSurface.Always
        content.focusFirst()
    }
    function keepKeyboard() {
        if (hasKeyboard && !menu.visible && !quick.visible && !calendar.visible) {
            requestActivate()
        }
    }
    function leaveKeyboard() {
        if (hasKeyboard) {
            surface.keyboard = LayerSurface.Never
            Overview.returnKeyboard()
        }
    }
    // For a panel next to an item of the dock, on the monitor and as if it was not hidden.
    function placeOf(item) {
        const at = item.mapToItem(content, 0, 0)
        const onScreen = area => Qt.rect(area.x + origin.x, area.y + origin.y, area.width, area.height)
        return {
            anchor: onScreen(content.atRest(Qt.rect(at.x, at.y, item.width, item.height))),
            passage: onScreen(content.atRest(content.area)),
            side: metrics.vertical ? side : "",
            inset: content.panelInset
        }
    }
    function openCalendar(item = content.calendarButton) {
        calendar.toggle(root, placeOf(item), item)
    }
    // The pins with this one before another, or at the end.
    function moved(pin, next) {
        const others = Desktop.pins.filter(one => Shell.nameOfPin(one) !== pin)
        const own = Desktop.pins.filter(one => Shell.nameOfPin(one) === pin)
        const place = others.findIndex(one => Shell.nameOfPin(one) === next)
        return place < 0 ? [...others, ...own] : [...others.slice(0, place), ...own, ...others.slice(place)]
    }
    // Outside of the dock, from the end where its button is.
    function openSession(item) {
        const { anchor, passage: dock } = placeOf(item)
        menu.openAt(root, {
            x: side === "left" ? dock.right + Theme.menuGap : side === "right" ? dock.left - Theme.menuGap : anchor.x,
            y: metrics.vertical ? anchor.bottom : side === "top" ? dock.bottom + Theme.menuGap : dock.top - Theme.menuGap,
            up: side !== "top",
            leftwards: side === "right"
        }, lists.ofSession(), "session", item)
    }
    function openMenu(items, point) {
        menu.openAt(root, { x: point.x + origin.x, y: point.y + origin.y }, items, "",
            hasKeyboard ? activeFocusItem : null)
    }

    title: qsTr("Dock")
    color: "transparent"
    flags: Qt.FramelessWindowHint
    visible: surface.ready
    onInUseChanged: {
        if (inUse) {
            leaving.stop()
        } else {
            leaving.restart()
        }
        updateAway()
    }
    onZoneAreaChanged: updateAway()
    onMetricsChanged: updateAway()

    // The pointer crosses a gap between the edge of the screen and the dock.
    Timer {
        id: leaving

        interval: Theme.dockLeaveDelay
        onTriggered: root.updateAway()
    }
    Connections {
        target: Shell
        function onChanged() { root.updateAway() }
    }
    // With the keyboard, what was chosen is the end of it. Escape in the menu comes back here.
    component Keeper: Connections {
        function onChosen(from) {
            if (from === root) {
                root.leaveKeyboard()
            }
        }
        function onLeft(from) {
            if (from === root) {
                Qt.callLater(root.keepKeyboard)
            }
        }
    }
    Keeper { target: root.menu }
    Keeper { target: root.quick }
    Keeper { target: root.calendar }
    FocusKeeper { window: root }
    LayerSurface {
        id: surface

        window: root
        output: root.output
        role: "dock"
        layer: LayerSurface.Above
        edges: (root.metrics.vertical ? Qt.TopEdge | Qt.BottomEdge : Qt.LeftEdge | Qt.RightEdge)
            | ({ top: Qt.TopEdge, bottom: Qt.BottomEdge, left: Qt.LeftEdge, right: Qt.RightEdge })[root.side]
        thickness: root.thickness
    }
    WindowShape {
        window: root
        input: root.away ? [root.hotEdge] : [content.area, ...(root.metrics.dockHides ? [root.hotEdge] : [])]
        glass: [content.area]
        radius: content.radius
        blurred: Theme.effectiveGlass > 0
    }
    Clock {
        id: clock

        hours24: Desktop.hours24
        seconds: Desktop.seconds
    }
    Item {
        x: root.hotEdge.x
        y: root.hotEdge.y
        width: root.hotEdge.width
        height: root.hotEdge.height

        HoverHandler { id: edge }
        // Also with files in the hand.
        DropArea {
            id: call

            anchors.fill: parent
            keys: ["text/uri-list"]
            onEntered: drag => drag.accept(Qt.IgnoreAction)
        }
    }
    DockContent {
        id: content

        anchors.fill: parent
        focus: true
        metrics: root.metrics
        entries: Shell.dock
        desktops: Shell.desktops
        desktopCount: Shell.desktopCount
        currentDesktop: Shell.currentDesktop
        time: clock.time
        date: clock.tinyDate
        magnifies: Desktop.arrangement.dockMagnifies
        tipLimit: root.screenArea.width / 2
        showsDate: Desktop.barDate
        showsDesktops: Desktop.barDesktops
        hidden: root.away
        overviewOpen: Overview.requested
        stateSymbols: StateSymbols.all
        battery: Battery.present ? Battery.percent : -1
        charging: Battery.charging
        quickOpen: root.quick.owner === root
        calendarOpen: root.calendar.owner === root
        sessionOpen: root.menu.owner === root && root.menu.kind === "session"
        unread: Notices.unread
        onPinMoved: (pin, next) => Desktop.pins = root.moved(pin, next)
        onUsed: entry => {
            root.leaveKeyboard()
            Shell.use(entry, root)
        }
        onLauncherRequested: {
            root.leaveKeyboard()
            Commands.ToggleLauncher()
        }
        onTrashRequested: {
            root.leaveKeyboard()
            root.works.openPlace(Places.trash, root)
        }
        onTrashMenuRequested: point => root.openMenu(root.works.ofTrash(root), point)
        onOverviewRequested: {
            root.leaveKeyboard()
            Overview.toggle()
        }
        onQuickRequested: item => root.quick.toggle(root, root.placeOf(item), item)
        onCalendarRequested: item => root.openCalendar(item)
        onSessionRequested: item => root.openSession(item)
        onVolumeStepped: step => {
            if (!root.quick.visible) {
                root.levels.stepVolume(4 * step)
            }
        }
        onEntryMenuRequested: (entry, point) => root.openMenu(entry.labelled
            ? root.lists.ofWindow(Shell.window(entry.windows[0])) : root.lists.ofEntry(entry, root), point)
        onMenuRequested: point => root.openMenu(root.lists.ofDock(root), point)
        onDesktopChosen: desktop => Shell.activateDesktop(desktop)
        onDesktopStepped: step => Shell.stepDesktop(step)
        onDesktopMenuRequested: (desktop, item) => root.openMenu(root.lists.ofDesktop(desktop), item.mapToItem(content, 0, 0))
        Keys.onEscapePressed: root.leaveKeyboard()
    }
}
