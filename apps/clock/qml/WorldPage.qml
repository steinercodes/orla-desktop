pragma ComponentBehavior: Bound
import QtQuick
import Orla
import Orla.App
import Orla.Settings

// The time here and in other cities.
Page {
    id: root

    required property WorldClock world
    property alias clock: here
    // Whether somebody sees it.
    property bool running: true
    // The rows show all that they have.
    property bool wide: false

    signal wanted(button: Item)

    function look() {
        const second = here.secondOfDay()
        dial.second = Theme.motionEnabled ? second : Math.floor(second)
    }

    // One more, which may come to be out of sight.
    function add(zone) {
        world.add(zone)
        rows.forceLayout()
        const last = cities.itemAt(cities.count - 1)
        if (last) {
            reveal(last)
        }
    }
    function takeKeyboard() {
        adding.forceActiveFocus(Qt.TabFocusReason)
    }

    topPadding: 0
    bottomPadding: 0
    sidePadding: 0
    maximumWidth: Infinity
    spacing: 0
    Component.onCompleted: look()

    Clock {
        id: here

        hours24: Desktop.hours24
        seconds: root.running
        onChanged: root.look()
    }
    Timer {
        running: root.running && Theme.motionEnabled
        interval: Theme.clockHandStep
        repeat: true
        triggeredOnStart: true
        onTriggered: root.look()
    }
    Item {
        id: head

        readonly property real room: width - 2 * Theme.clockHeadSide
        // One beside the other, or one under the other.
        readonly property bool isRow: dial.width + Theme.clockHeadGap + words.width <= room

        width: parent?.width ?? 0
        height: Theme.clockHeadTop + Theme.clockHeadBottom
            + (isRow ? Math.max(dial.height, words.height) : dial.height + Theme.clockHeadGap + words.height)

        Dial {
            id: dial

            x: head.isRow ? (head.width - width - Theme.clockHeadGap - words.width) / 2 : (head.width - width) / 2
            y: Theme.clockHeadTop + (head.isRow ? Math.max(0, words.height - height) / 2 : 0)
            Accessible.name: here.time
        }
        TextColumn {
            id: words

            x: head.isRow ? dial.x + dial.width + Theme.clockHeadGap : (head.width - width) / 2
            y: head.isRow ? Theme.clockHeadTop + Math.max(0, dial.height - height) / 2 : dial.y + dial.height + Theme.clockHeadGap
            width: Math.min(head.room, Math.max(time.implicitWidth, date.implicitWidth))

            Label {
                id: time

                text: here.time
                size: Theme.clockTimeSize
                weight: 300
                leading: Theme.clockTimeLeading
                letterSpacing: Theme.clockTimeSpacing
                tabularDigits: true
            }
            Item {
                width: 1
                height: Theme.clockDateTop
            }
            Label {
                id: date

                width: Math.min(implicitWidth, words.width)
                text: here.dayDate
                color: Theme.ink2
                wrapMode: Text.Wrap
            }
        }
    }
    Rectangle {
        width: parent?.width ?? 0
        height: 1
        color: Theme.line
    }
    Item {
        width: parent?.width ?? 0
        height: Theme.clockCitiesTop + bar.height + rows.height + Theme.clockCitiesSide

        Item {
            id: bar

            x: Theme.clockCitiesSide
            y: Theme.clockCitiesTop
            width: parent.width - 2 * x
            height: Math.max(adding.height, title.height)

            Label {
                id: title

                x: Theme.groupTitlePadding
                anchors.verticalCenter: parent.verticalCenter
                width: adding.x - x
                text: qsTr("Other cities")
                size: Theme.f0
                weight: 600
                color: Theme.ink3
                elide: Text.ElideRight
                Accessible.role: Accessible.Heading
            }
            IconButton {
                id: adding

                x: parent.width - width
                symbol: "plus"
                text: qsTr("Add a city")
                onClicked: root.wanted(adding)
            }
        }
        Column {
            id: rows

            x: Theme.clockCitiesSide
            y: bar.y + bar.height
            width: parent.width - 2 * x
            Accessible.role: Accessible.List
            Accessible.name: qsTr("Other cities")

            Repeater {
                id: cities

                model: root.world.cities

                CityRow {
                    id: row

                    required property int index

                    width: rows.width
                    wide: root.wide
                    onRemoved: {
                        // The next one gets the keyboard, or the button that adds.
                        const next = cities.itemAt(index + 1) ?? cities.itemAt(index - 1)
                        if (next) {
                            (next as CityRow).takeKeyboard()
                        } else {
                            root.takeKeyboard()
                        }
                        root.world.remove(entry.zone)
                    }
                }
            }
        }
    }
}
