pragma ComponentBehavior: Bound
import QtQuick
import Orla
import Orla.Services

// The stopwatch.
Item {
    id: root

    property bool running: true
    property real shown: 0

    function look() {
        shown = Stopwatch.time()
    }
    function takeKeyboard() {
        going.forceActiveFocus(Qt.TabFocusReason)
    }

    onRunningChanged: look()
    Component.onCompleted: look()
    Connections {
        target: Stopwatch
        function onChanged() { root.look() }
    }
    Timer {
        running: root.running && Stopwatch.running
        interval: Theme.motionEnabled ? Theme.clockDigitStep : 3 * Theme.clockDigitStep
        repeat: true
        onTriggered: root.look()
    }
    // As high as with its usual digits, so that nothing moves when there is an hour before them.
    Item {
        id: place

        x: Theme.clockHeadSide
        y: Theme.watchTop
        width: root.width - 2 * x
        height: Math.round(Theme.watchTimeSize)

        component Digits: Label {
            weight: 300
            leading: 1
            letterSpacing: Theme.watchTimeSpacing
            tabularDigits: true
        }

        Digits {
            id: whole

            visible: false
            text: time.text
            size: Theme.watchTimeSize
        }
        Digits {
            id: time

            anchors.centerIn: parent
            text: DurationText.hundredths(root.shown)
            size: Theme.watchTimeSize * Math.min(1, place.width / Math.max(1, whole.implicitWidth))
            Accessible.name: DurationText.spoken(root.shown)
        }
    }
    Row {
        id: buttons

        anchors.horizontalCenter: parent.horizontalCenter
        y: place.y + place.height + Theme.watchGap
        spacing: Theme.watchButtonGap

        Button {
            width: Math.max(implicitWidth, Theme.watchButtonLeast)
            enabled: Stopwatch.begun
            text: Stopwatch.running ? qsTr("Lap") : qsTr("Reset")
            onClicked: Stopwatch.running ? Stopwatch.lap() : Stopwatch.reset()
        }
        Button {
            id: going

            width: Math.max(implicitWidth, Theme.watchButtonLeast)
            primary: true
            text: Stopwatch.running ? qsTr("Stop") : Stopwatch.begun ? qsTr("Continue") : qsTr("Start")
            onClicked: Stopwatch.toggle()
        }
    }
    ListView {
        id: laps

        anchors.horizontalCenter: parent.horizontalCenter
        y: buttons.y + buttons.height + Theme.watchGap
        width: Math.min(Theme.watchLapsWidth, root.width - 2 * Theme.clockHeadSide)
        height: Math.max(0, root.height - Theme.watchBottom - y)
        clip: true
        model: Stopwatch.laps
        boundsBehavior: Flickable.StopAtBounds
        acceptedButtons: Qt.NoButton
        activeFocusOnTab: contentHeight > height
        keyNavigationEnabled: false
        highlightFollowsCurrentItem: false
        Accessible.role: Accessible.List
        Accessible.name: qsTr("Laps")
        onCountChanged: positionViewAtBeginning()
        Keys.onUpPressed: contentY = Math.max(0, contentY - Theme.clockCityHeight)
        Keys.onDownPressed: contentY = Math.min(contentHeight - height, contentY + Theme.clockCityHeight)

        delegate: Item {
            id: row

            required property lap entry
            readonly property color ink: entry.fastest ? Theme.accentColor("mata") : entry.slowest ? Theme.accentColor("coral") : Theme.ink
            readonly property real column: Math.min(Theme.watchLapColumn * Theme.textFactor, (width - 2 * Theme.watchLapPadding) / 3)

            width: laps.width
            height: own.implicitHeight + 2 * Theme.watchLapVerticalPadding + 1
            Accessible.role: Accessible.ListItem
            Accessible.name: {
                const words = [name.text, DurationText.spoken(entry.own)]
                if (entry.fastest || entry.slowest) {
                    words.push(entry.fastest ? qsTr("the fastest") : qsTr("the slowest"))
                }
                return words.join(", ")
            }

            Label {
                id: name

                x: Theme.watchLapPadding
                y: Theme.watchLapVerticalPadding
                width: row.width - 2 * x - 2 * row.column
                text: qsTr("Lap %1").arg(row.entry.number)
                color: row.ink
                tabularDigits: true
                elide: Text.ElideRight
                Accessible.ignored: true
            }
            Label {
                id: own

                x: row.width - Theme.watchLapPadding - 2 * row.column
                y: name.y
                width: row.column
                text: DurationText.hundredths(row.entry.own)
                color: row.ink
                tabularDigits: true
                horizontalAlignment: Text.AlignRight
                Accessible.ignored: true
            }
            Label {
                x: own.x + row.column
                y: name.y
                width: row.column
                text: DurationText.hundredths(row.entry.total)
                color: Theme.ink2
                tabularDigits: true
                horizontalAlignment: Text.AlignRight
                Accessible.ignored: true
            }
            Rectangle {
                y: parent.height - 1
                width: parent.width
                height: 1
                color: Theme.line
            }
        }

        FocusRing {
            parent: laps
            inset: true
            byKeyboard: laps.activeFocus
            focused: laps.activeFocus
            controlRadius: Theme.fileRowRadius
        }
        ScrollBar {
            parent: laps
            x: laps.width - width
            height: laps.height
            orientation: Qt.Vertical
            near: hover.hovered
            size: laps.visibleArea.heightRatio
            position: laps.visibleArea.yPosition
            onPositionChanged: {
                if (pressed) {
                    laps.contentY = position * laps.contentHeight
                }
            }
        }
        HoverHandler { id: hover }
    }
}
