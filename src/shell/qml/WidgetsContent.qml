import QtQuick
import Orla
import Orla.Shell

// What is on the desktop at the right: the clock, what comes next, how the computer is, and what is playing. Each one can be
// taken away.
Item {
    id: root

    required property screenLayout metrics
    required property string time
    required property string weekday
    required property string date
    property bool showsClock: true
    property bool showsAgenda: true
    property bool showsPerformance: false
    property bool showsMedia: false
    // The height of the monitor.
    property real room: Infinity
    readonly property list<rect> areas: [clock, agenda, performance, media].filter(widget => widget.visible)
        .map(widget => areaOf(widget))
    // What takes the pointer: also the buttons that remove them.
    readonly property list<rect> touched: [...areas, ...[clockTools, agendaTools, performanceTools, mediaTools].filter(tools => tools.visible)
        .map(tools => tools.corner)]
    // With large letters on a small monitor, the performance gives its place to the others.
    readonly property bool fits: [clock, agenda, media].filter(widget => widget.visible)
        .reduce((height, widget) => height + widget.implicitHeight + Theme.widgetSpacing, performance.implicitHeight)
        <= room - metrics.insetTop - metrics.insetBottom - 2 * Theme.widgetTopMargin

    signal clockRequested()
    signal calendarRequested()
    signal mediaRequested()
    // By the name of its preference.
    signal removed(widget: string)
    signal menuRequested(widget: string, point: point)

    function areaOf(widget) {
        return Qt.rect(column.x, column.y + widget.y, widget.width, widget.height)
    }

    // wgR and wgT of design/Main.dc.html.
    implicitWidth: column.width + metrics.insetRight + Theme.widgetMargin
    implicitHeight: column.height + metrics.insetTop + Theme.widgetTopMargin

    Column {
        id: column

        x: root.width - width - root.metrics.insetRight - Theme.widgetMargin
        y: root.metrics.insetTop + Theme.widgetTopMargin
        width: Theme.widgetWidth
        spacing: Theme.widgetSpacing

        ClockContent {
            id: clock

            visible: root.showsClock
            width: parent.width
            time: root.time
            weekday: root.weekday
            date: root.date
            onClicked: root.clockRequested()
        }
        AgendaContent {
            id: agenda

            visible: root.showsAgenda
            width: parent.width
            onClicked: root.calendarRequested()
        }
        PerformanceContent {
            id: performance

            visible: root.showsPerformance && root.fits
            width: parent.width
        }
        MediaContent {
            id: media

            visible: root.showsMedia
            width: parent.width
            onClicked: root.mediaRequested()
        }
    }
    WidgetTools {
        id: clockTools

        widget: clock
        title: qsTr("Clock")
        onRemoved: root.removed("clock")
        onMenuRequested: point => root.menuRequested("clock", point)
    }
    WidgetTools {
        id: agendaTools

        widget: agenda
        title: qsTranslate("AgendaContent", "Next")
        onRemoved: root.removed("agenda")
        onMenuRequested: point => root.menuRequested("agenda", point)
    }
    WidgetTools {
        id: performanceTools

        widget: performance
        title: qsTranslate("PerformanceContent", "Performance")
        onRemoved: root.removed("performance")
        onMenuRequested: point => root.menuRequested("performance", point)
    }
    WidgetTools {
        id: mediaTools

        widget: media
        title: qsTranslate("MediaTile", "What is playing")
        onRemoved: root.removed("media")
        onMenuRequested: point => root.menuRequested("media", point)
    }
}
