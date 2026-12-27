pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Orla
import Orla.Calendar

// A month and what the chosen day has: the left side of "Calendário e avisos" in design/Main.dc.html.
Item {
    id: root

    // 0 for Sunday and 1 for Monday.
    property int firstDay: 0
    // The day that the person chose, as Agenda writes it, and the month that is shown, from the one of today.
    property string chosen: Agenda.today
    property int months: 0
    readonly property list<calendarDay> days: Agenda.today !== "" ? Agenda.month(months, firstDay) : []

    // The person asked for this day in the application.
    signal opened(day: string)

    function reset() {
        months = 0
        chosen = Qt.binding(() => Agenda.today)
    }
    // As in every calendar, the arrows go from day to day, also to another month.
    function step(from, days) {
        chosen = Agenda.daysAfter(from, days)
        months = Agenda.monthsUntil(chosen)
        const place = root.days.findIndex(day => day.id === chosen)
        cells.itemAt(place)?.forceActiveFocus(Qt.TabFocusReason)
    }
    // The days are made again, and one of them has the keyboard.
    function turn(count, place) {
        months += count
        cells.itemAt(place)?.forceActiveFocus(Qt.TabFocusReason)
    }

    readonly property real exactHeight: column.exactHeight + 2 * Theme.calendarVerticalPadding

    implicitHeight: Math.round(exactHeight)

    TextColumn {
        id: column

        x: Theme.calendarPadding
        y: Theme.calendarVerticalPadding
        width: parent.width - 2 * x
        spacing: Theme.calendarSpacing

        Item {
            width: parent.width
            height: Theme.iconButtonSize

            Label {
                x: Theme.calendarPadding
                anchors.verticalCenter: parent.verticalCenter
                width: before.x - x
                text: Agenda.today !== "" ? Agenda.monthName(root.months) : ""
                size: Theme.f3
                weight: 650
                elide: Text.ElideRight
                Accessible.role: Accessible.Heading
            }
            IconButton {
                id: before

                x: after.x - width
                symbol: "left"
                text: qsTr("Previous month")
                onClicked: --root.months
            }
            IconButton {
                id: after

                x: parent.width - width
                symbol: "right"
                text: qsTr("Next month")
                onClicked: ++root.months
            }
        }
        TextColumn {
            width: parent.width
            spacing: Theme.calendarDayGap

            Row {
                id: head

                readonly property real exactHeight: Theme.f0 * Theme.pageLeading + 2 * Theme.calendarVerticalPadding
                readonly property real cellWidth: (width - 6 * spacing) / 7

                width: parent.width
                spacing: Theme.calendarDayGap

                Repeater {
                    model: Agenda.weekLetters(root.firstDay)

                    Label {
                        required property string modelData
                        required property int index

                        width: head.cellWidth
                        height: implicitHeight + 2 * Theme.calendarVerticalPadding
                        horizontalAlignment: Text.AlignHCenter
                        text: modelData
                        size: Theme.f0
                        weight: 600
                        color: Theme.frameInk3
                        Accessible.name: Agenda.weekNames(root.firstDay)[index]
                    }
                }
            }
            Grid {
                id: grid

                width: parent.width
                columns: 7
                spacing: Theme.calendarDayGap
                Accessible.role: Accessible.Table
                Accessible.name: Agenda.today !== "" ? Agenda.monthName(root.months) : ""

                Repeater {
                    id: cells

                    model: root.days

                    T.AbstractButton {
                        id: cell

                        required property calendarDay modelData
                        required property int index
                        readonly property bool isChosen: modelData.id === root.chosen
                        // One stop for Tab: the chosen day, or the first one when it is in another month.
                        readonly property bool isStop: isChosen
                            || (index === 0 && !root.days.some(day => day.id === root.chosen))

                        implicitWidth: head.cellWidth
                        implicitHeight: Theme.calendarDayHeight
                        focusPolicy: isStop || activeFocus ? Qt.StrongFocus : Qt.ClickFocus
                        hoverEnabled: true
                        text: modelData.text
                        checked: isChosen
                        Accessible.role: Accessible.Cell
                        Accessible.name: modelData.today ? qsTr("%1, today").arg(text) : text
                        Accessible.selected: isChosen
                        onClicked: root.chosen = modelData.id
                        Keys.onReturnPressed: event => { if (!event.isAutoRepeat) click() }
                        Keys.onEnterPressed: event => { if (!event.isAutoRepeat) click() }
                        Keys.onLeftPressed: root.step(modelData.id, -1)
                        Keys.onRightPressed: root.step(modelData.id, 1)
                        Keys.onUpPressed: root.step(modelData.id, -7)
                        Keys.onDownPressed: root.step(modelData.id, 7)
                        Keys.onPressed: event => {
                            if (event.key === Qt.Key_PageUp || event.key === Qt.Key_PageDown) {
                                event.accepted = true
                                root.turn(event.key === Qt.Key_PageUp ? -1 : 1, index)
                            }
                        }
                        background: Rectangle {
                            radius: Theme.calendarDayRadius
                            color: cell.modelData.today ? Theme.accent : cell.isChosen ? Theme.fill2
                                : cell.hovered ? Theme.fill : "transparent"

                            Rectangle {
                                visible: cell.isChosen && cell.modelData.today
                                anchors.fill: parent
                                anchors.margins: -border.width
                                radius: parent.radius + border.width
                                color: "transparent"
                                border.width: Theme.calendarDayGap
                                border.color: Theme.selection2
                            }
                            FocusRing {
                                byKeyboard: cell.visualFocus
                                focused: cell.activeFocus
                                controlRadius: Theme.calendarDayRadius
                            }
                        }
                        contentItem: Item {
                            Label {
                                anchors.centerIn: parent
                                text: cell.modelData.number
                                weight: cell.modelData.today ? 700 : 450
                                color: cell.modelData.today ? Theme.accentInk : cell.modelData.inMonth ? Theme.ink : Theme.frameInk3
                                tabularDigits: true
                                Accessible.ignored: true
                            }
                            Rectangle {
                                visible: cell.modelData.color !== ""
                                anchors.horizontalCenter: parent.horizontalCenter
                                y: parent.height - height - Theme.calendarMarkOffset
                                width: Theme.calendarMarkSize
                                height: width
                                radius: width / 2
                                color: cell.modelData.today ? Theme.accentInk : Theme.accentColor(cell.modelData.color)
                            }
                        }
                    }
                }
            }
        }
        Item {
            readonly property real exactHeight: items.exactHeight + Theme.calendarItemsTop + 2 * Theme.calendarVerticalPadding + 1

            width: parent.width
            height: Math.round(exactHeight)

            Rectangle {
                y: Theme.calendarVerticalPadding
                width: parent.width
                height: 1
                color: Theme.controlLine
            }
            TextColumn {
                id: items

                readonly property list<agendaItem> all: Agenda.today !== "" ? Agenda.items(root.chosen) : []

                x: Theme.calendarPadding
                y: Theme.calendarVerticalPadding + 1 + Theme.calendarItemsTop
                width: parent.width - 2 * x
                spacing: Theme.calendarItemsGap

                Label {
                    width: parent.width
                    text: Agenda.today !== "" ? Agenda.dayName(root.chosen) : ""
                    weight: 600
                    elide: Text.ElideRight
                    Accessible.role: Accessible.Heading
                }
                Repeater {
                    model: items.all

                    Item {
                        id: line

                        required property agendaItem modelData
                        readonly property string when: modelData.holiday ? qsTr("holiday") : modelData.time !== "" ? modelData.time : qsTr("all day")

                        readonly property real exactHeight: title.exactHeight

                        width: items.width
                        height: title.height
                        Accessible.role: Accessible.StaticText
                        Accessible.name: [modelData.title, when].join(", ")

                        Rectangle {
                            // .dot, with the margin that the prototype gives it here.
                            y: (parent.height - height + Theme.agendaMarkTop) / 2
                            width: Theme.dotSize
                            height: width
                            radius: width / 2
                            color: Theme.accentColor(line.modelData.color)
                        }
                        Label {
                            id: title

                            x: Theme.dotSize + Theme.calendarItemGap
                            width: time.x - Theme.calendarItemGap - x
                            text: line.modelData.title
                            elide: Text.ElideRight
                            Accessible.ignored: true
                        }
                        Label {
                            id: time

                            x: parent.width - width
                            text: line.when
                            color: Theme.ink2
                            tabularDigits: true
                            Accessible.ignored: true
                        }
                    }
                }
                Label {
                    visible: items.all.length === 0
                    width: parent.width
                    text: qsTr("Nothing on this day.")
                    color: Theme.frameInk3
                    elide: Text.ElideRight
                }
                Item {
                    readonly property real exactHeight: Theme.calendarOpenTop + open.implicitHeight

                    width: parent.width
                    height: exactHeight

                    Button {
                        id: open

                        y: Theme.calendarOpenTop
                        text: qsTr("Open in the calendar")
                        onClicked: root.opened(root.chosen)
                    }
                }
            }
        }
    }
}
