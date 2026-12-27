import QtQuick
import Orla
import Orla.Services
import Orla.Settings
import Orla.Shell
import Orla.Surfaces

// The widgets, on the desktop and under the windows. In a window of their own so that the compositor blurs the wallpaper.
Window {
    id: root

    required property string output
    required property screenLayout metrics
    required property MenuWindow menu
    required property MenuLists lists

    title: qsTr("On the desktop")
    color: "transparent"
    flags: Qt.FramelessWindowHint
    visible: surface.ready && (Desktop.clock || Desktop.agenda || content.showsPerformance || content.showsMedia)

    LayerSurface {
        id: surface

        window: root
        output: root.output
        role: "dock"
        layer: LayerSurface.Below
        edges: Qt.TopEdge | Qt.RightEdge
        thickness: Math.max(content.implicitWidth, content.implicitHeight) + Theme.shadowRoom
    }
    WindowShape {
        window: root
        // Nothing while the overview hides them.
        input: content.opacity === 0 ? [] : content.touched
        glass: content.opacity === 0 ? [] : content.areas
        radius: Theme.widgetRadius
        blurred: Theme.effectiveGlass > 0
    }
    MediaOpener { id: opener }
    Clock {
        id: clock

        hours24: Desktop.hours24
    }
    WidgetsContent {
        id: content

        anchors.fill: parent
        metrics: root.metrics
        time: clock.time
        weekday: clock.weekday
        date: clock.longDate
        showsClock: Desktop.clock
        showsAgenda: Desktop.agenda
        showsPerformance: Desktop.performance && ComputerLoad.known
        showsMedia: Desktop.media && Media.available
        room: root.Screen.height
        onClockRequested: Shell.openClock(false, root)
        onCalendarRequested: Shell.openCalendar("", root)
        onMediaRequested: opener.open(root)
        onRemoved: widget => root.lists.removeWidget(widget)
        // This window is at the right of the monitor.
        onMenuRequested: (widget, point) => root.menu.openAt(root, Qt.point(root.Screen.width - root.width + point.x, point.y), root.lists.ofWidget(widget, root), "", null)
        opacity: Overview.open ? 0 : 1
        layer.enabled: opacity < 1

        Behavior on opacity {
            enabled: Theme.motionEnabled
            NumberAnimation {
                duration: Theme.fadeDuration
                easing.type: Easing.BezierSpline
                easing.bezierCurve: Theme.standardCurve
            }
        }
    }
}
