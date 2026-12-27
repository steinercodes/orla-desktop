pragma ComponentBehavior: Bound
import QtQuick
import Orla
import Orla.Services
import Orla.Settings
import Orla.Shell
import Orla.Surfaces

// The bar of a monitor. Taller than the bar itself, for its shadow.
Window {
    id: root

    required property string output
    required property screenLayout metrics
    required property MenuWindow menu
    required property MenuLists lists
    required property QuickWindow quick
    required property CalendarWindow calendar
    required property Levels levels

    readonly property bool above: metrics.barPosition !== "bottom"
    // On the monitor, for the menus.
    readonly property int offset: above ? 0 : Screen.height - height
    readonly property bool hasKeyboard: surface.keyboard !== LayerSurface.Never
    // Where it takes the pointer, on the monitor.
    readonly property list<rect> taken: visible
        ? content.areas.map(area => Qt.rect(area.x, area.y + offset, area.width, area.height)) : []

    function focusBar() {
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
    function openCalendar(item = content.calendarButton) {
        const at = item.mapToItem(content, 0, 0)
        calendar.toggle(root, { anchor: Qt.rect(at.x, at.y + offset, item.width, item.height), passage: islandOf(item) }, item)
    }
    // The island below an item, on the monitor.
    function islandOf(item) {
        const at = item.mapToItem(content, 0, 0)
        const island = content.areas.find(area => at.x >= area.x && at.x < area.x + area.width)
        return Qt.rect(island.x, island.y + offset, island.width, island.height)
    }
    // Next to an item, as the menus of the prototype.
    function openMenu(kind, items, item) {
        const at = item.mapToItem(content, 0, 0)
        const top = at.y + offset
        menu.openAt(root, {
            x: at.x,
            y: above ? top + item.height + Theme.menuGap : top - Theme.menuGap,
            up: !above,
            passage: islandOf(item)
        }, items, kind, item)
    }

    title: qsTr("Bar")
    color: "transparent"
    flags: Qt.FramelessWindowHint
    visible: surface.ready && !metrics.joined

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
        edges: Qt.LeftEdge | Qt.RightEdge | (root.above ? Qt.TopEdge : Qt.BottomEdge)
        thickness: root.metrics.barHeight + Theme.shadowRoom
    }
    WindowShape {
        window: root
        input: content.areas
        glass: content.areas
        radius: content.radius
        blurred: Theme.effectiveGlass > 0
    }
    Clock {
        id: clock

        hours24: Desktop.hours24
        seconds: Desktop.seconds
    }
    BarContent {
        id: content

        anchors.fill: parent
        metrics: root.metrics
        desktops: Shell.desktops
        desktopCount: Shell.desktopCount
        currentDesktop: Shell.currentDesktop
        applicationName: Shell.activeApplication.name
        time: clock.time
        date: clock.shortDate
        showsMenus: Desktop.barMenus
        showsDate: Desktop.barDate
        showsDesktops: Desktop.barDesktops
        overviewOpen: Overview.requested
        stateSymbols: StateSymbols.all
        battery: Battery.present ? Battery.percent : -1
        charging: Battery.charging
        showsPercent: PowerPreferences.showPercent
        quickOpen: root.quick.owner === root
        calendarOpen: root.calendar.owner === root
        unread: Notices.unread
        quiet: NoticePreferences.quiet
        openedMenu: root.menu.owner === root ? root.menu.kind : ""
        onMenuRequested: (kind, item) => {
            if (root.menu.owner === root && root.menu.kind === kind) {
                root.menu.close()
                return
            }
            root.openMenu(kind, root.lists.ofBar(kind, root), item)
        }
        onBarMenuRequested: point => root.menu.openAt(root, { x: point.x, y: point.y + root.offset },
            root.lists.ofBarPlace(root), "", null)
        onTapped: {
            root.menu.close()
            root.quick.close()
            root.calendar.close()
        }
        onQuickRequested: item => {
            const at = item.mapToItem(content, 0, 0)
            root.quick.toggle(root, { anchor: Qt.rect(at.x, at.y + root.offset, item.width, item.height), passage: root.islandOf(item) }, item)
        }
        onCalendarRequested: item => root.openCalendar(item)
        // With the panel open there is a slider to see.
        onVolumeStepped: step => {
            if (!root.quick.visible) {
                root.levels.stepVolume(4 * step)
            }
        }
        onOverviewRequested: {
            root.leaveKeyboard()
            Overview.toggle()
        }
        onDesktopChosen: desktop => Shell.activateDesktop(desktop)
        onDesktopStepped: step => Shell.stepDesktop(step)
        onDesktopMenuRequested: (desktop, item) => root.openMenu("", root.lists.ofDesktop(desktop), item)
        Keys.onEscapePressed: root.leaveKeyboard()
    }
}
