pragma ComponentBehavior: Bound
import QtQml
import QtQuick
import Orla.Settings
import Orla.Shell
import Orla.Surfaces

// All that belongs to one monitor.
QtObject {
    id: root

    required property string name
    required property rect geometry
    required property bool primary
    required property MenuWindow menu
    required property MenuLists lists
    required property LauncherWindow launcher
    required property QuickWindow quick
    required property CalendarWindow calendar
    required property Levels levels
    required property OverviewDrag drag
    required property FileWorks works

    readonly property screenLayout metrics: Shell.layout(Desktop.arrangement, geometry, Shell.applicationCount, primary)
    readonly property DockWindow dock: dockMaker.object as DockWindow

    // Where the time is.
    function openCalendar() {
        if (metrics.joined) {
            dock?.openCalendar()
        } else {
            bar.openCalendar()
        }
    }
    function focusBar() {
        if (metrics.joined) {
            dock?.focusDock()
        } else {
            bar.focusBar()
        }
    }

    property BackgroundWindow background: BackgroundWindow {
        output: root.name
        metrics: root.metrics
        primary: root.primary
        menu: root.menu
        lists: root.lists
        works: root.works
    }
    property WidgetsWindow widgets: WidgetsWindow {
        output: root.name
        metrics: root.metrics
        menu: root.menu
        lists: root.lists
    }
    property BarWindow bar: BarWindow {
        output: root.name
        metrics: root.metrics
        menu: root.menu
        lists: root.lists
        quick: root.quick
        calendar: root.calendar
        levels: root.levels
    }
    // Not a Loader: a window inside of one waits for the window of that item, which does not exist here.
    property Instantiator dockMaker: Instantiator {
        active: root.primary

        DockWindow {
            output: root.name
            screenArea: root.geometry
            metrics: root.metrics
            menu: root.menu
            lists: root.lists
            quick: root.quick
            calendar: root.calendar
            levels: root.levels
            works: root.works
        }
    }
    property OverviewWindow overview: OverviewWindow {
        output: root.name
        geometry: root.geometry
        metrics: root.metrics
        drag: root.drag
        menu: root.menu
        lists: root.lists
        taken: [...root.bar.taken, ...(root.dock?.taken ?? [])]
    }
    property ShieldWindow shield: ShieldWindow {
        output: root.name
        guarded: [root.menu, root.quick, root.calendar, root.launcher]
    }
    property Reservation top: Reservation {
        output: root.name
        edge: Qt.TopEdge
        space: root.metrics.insetTop + root.metrics.gap
    }
    property Reservation bottom: Reservation {
        output: root.name
        edge: Qt.BottomEdge
        space: root.metrics.insetBottom + root.metrics.gap
    }
    property Reservation left: Reservation {
        output: root.name
        edge: Qt.LeftEdge
        space: root.metrics.insetLeft + root.metrics.gap
    }
    property Reservation right: Reservation {
        output: root.name
        edge: Qt.RightEdge
        space: root.metrics.insetRight + root.metrics.gap
    }
}
