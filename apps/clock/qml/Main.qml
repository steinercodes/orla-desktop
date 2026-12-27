pragma ComponentBehavior: Bound
import QtQuick
import Orla
import Orla.App
import Orla.Services

// The window of the application: design/Relogio.dc.html.
AppWindow {
    id: root

    // The world, the stopwatch or the timer.
    property int page: 0
    readonly property alias world: zones
    readonly property bool isSeen: visible && visibility !== Window.Minimized
    readonly property real side: Theme.clockPadding - Theme.frameSide

    function addCity(button) {
        const offered = zones.offered().map(one => ({ label: one.name, symbol: "globe", run: () => here.add(one.zone) }))
        const other = { label: qsTr("Another city…"), symbol: "search", run: () => cities.ask() }
        menu.openUnder(button, offered.length > 0 ? [...offered, { separator: true }, other] : [other])
    }

    title: qsTr("Clock")
    // Of dados/aplicativos.json.
    preferredSize: Qt.size(580, 540)
    minimumWidth: 360 - 2 * Theme.frameSide
    minimumHeight: 420 - Theme.frameTop - Theme.frameSide
    onRequested: {
        if (App.purpose !== "") {
            page = App.purpose === "timer" ? 2 : 1
        }
    }

    WorldClock {
        id: zones

        onSaveFailed: message.say(qsTr("The change could not be saved"))
    }
    Connections {
        target: Countdown
        function onSaveFailed() { message.say(qsTr("The change could not be saved")) }
    }
    Connections {
        target: Stopwatch
        function onSaveFailed() { message.say(qsTr("The change could not be saved")) }
    }
    SegmentedControl {
        id: tabs

        x: Math.max(root.side, (root.width - width) / 2)
        y: Theme.contentLine
        width: implicitWidth
        focus: true
        pages: true
        maximumWidth: root.width - 2 * root.side
        options: [qsTr("Time"), qsTr("Stopwatch"), qsTr("Timer")]
        symbols: ["clock", "stopwatch", "timer"]
        symbolsWithText: true
        currentIndex: root.page
        label: qsTr("Clock")
        onActivated: index => root.page = index
    }
    ContentSheet {
        id: sheet

        x: root.side
        y: tabs.y + tabs.height + Theme.clockTabsGap
        width: root.width - 2 * x
        height: root.height - root.side - y

        WorldPage {
            id: here

            anchors.fill: parent
            visible: root.page === 0
            running: visible && root.isSeen
            // ".fr" of design/orla-kit.css, whose third part leaves at this width.
            wide: root.width + 2 * Theme.frameSide > 600
            world: zones
            onWanted: button => root.addCity(button)
        }
        WatchPage {
            anchors.fill: parent
            visible: root.page === 1
            running: visible && root.isSeen
        }
        TimerPage {
            anchors.fill: parent
            visible: root.page === 2
            running: visible && root.isSeen
            onMissed: message.say(qsTr("Time is up"))
        }
    }
    AppMenu { id: menu }
    CityDialog {
        id: cities

        world: zones
        onPicked: zone => here.add(zone)
    }
    AppMessage { id: message }
}
