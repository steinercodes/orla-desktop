pragma ComponentBehavior: Bound
import QtQuick
import Orla
import Orla.App
import Orla.Calendar

// The month, with what each day has: the first sheet of design/Calendario.dc.html.
ContentSheet {
    id: root

    // 0 for Sunday and 1 for Monday.
    property int firstDay: 0
    required property string chosen
    // From the one of today.
    property int months: 0
    property string lastToday: ""
    property string trouble: ""
    readonly property int weeks: Agenda.today !== "" ? Agenda.weeks(months, firstDay) : 5
    readonly property list<calendarDay> days: Agenda.today !== "" ? Agenda.month(months, firstDay) : []
    readonly property int most: weeks > 5 ? 2 : 3
    // As high as it takes to show what the days have, as far as the design shows it. Otherwise it only counts what does
    // not fit.
    property bool spreads: false
    readonly property int leastHeight: {
        const busiest = Agenda.today !== "" ? Math.max(...days.slice(0, 7 * weeks).map(day => Agenda.items(day.id).length)) : 0
        const items = spreads ? Math.min(busiest, most) : 0
        const day = 1 + Theme.planDayPadding + Theme.planNumberSize + Theme.planDayBottom
            + items * (Theme.f0 * Theme.planItemLeading + 2 * Theme.planItemVerticalPadding + Theme.planItemGap)
            + (busiest > items ? Theme.planItemGap + Theme.f0 * Theme.pageLeading : 0)
        return Math.max(Theme.planMonthHeight, Math.round(head.y + head.exactHeight + weeks * day))
    }

    signal dayChosen(day: string)
    signal added(day: string)
    signal picked(item: agendaItem)
    signal moved(item: agendaItem, day: string)

    function show(day) {
        months = Agenda.monthsUntil(day)
    }
    // The mark of the keyboard is only there with Qt.TabFocusReason.
    function takeKeyboard(reason) {
        const place = days.findIndex(day => day.id === chosen)
        cells.itemAt(Math.max(0, place))?.forceActiveFocus(reason)
    }

    Component.onCompleted: lastToday = Agenda.today

    // The month that is shown stays, when the one of today is another one.
    Connections {
        target: Agenda
        function onChanged() {
            if (Agenda.today !== root.lastToday) {
                root.months += Agenda.monthsUntil(root.lastToday)
                root.lastToday = Agenda.today
            }
        }
    }
    Item {
        id: bar

        width: parent.width
        height: Theme.toolBarHeight + 1

        Label {
            x: Theme.toolBarPadding + Theme.planTitleOffset
            width: today.x - Theme.toolBarGap - x
            height: Theme.toolBarHeight
            text: Agenda.today !== "" ? Agenda.monthName(root.months) : ""
            size: Theme.f4
            weight: 650
            letterSpacing: -.015
            elide: Text.ElideRight
            Accessible.role: Accessible.Heading
        }
        Button {
            id: today

            x: before.x - Theme.toolBarGap - width
            y: (Theme.toolBarHeight - height) / 2
            text: qsTr("Today")
            onClicked: root.dayChosen(Agenda.today)
        }
        IconButton {
            id: before

            x: after.x - Theme.toolBarGap - width
            y: (Theme.toolBarHeight - height) / 2
            symbol: "left"
            text: qsTr("Previous month")
            onClicked: --root.months
        }
        IconButton {
            id: after

            x: parent.width - Theme.toolBarPadding - width
            y: (Theme.toolBarHeight - height) / 2
            symbol: "right"
            text: qsTr("Next month")
            onClicked: ++root.months
        }
        Rectangle {
            y: parent.height - 1
            width: parent.width
            height: 1
            color: Theme.line
        }
    }
    TroubleStrip {
        id: strip

        y: bar.height
        width: parent.width
        height: visible ? implicitHeight : 0
        visible: text !== ""
        text: root.trouble
    }
    Item {
        id: head

        readonly property real exactHeight: Theme.f0 * Theme.pageLeading + 2 * Theme.planHeadVerticalPadding + 1

        y: strip.y + strip.height
        width: parent.width
        height: exactHeight

        Repeater {
            model: Agenda.weekNames(root.firstDay)

            Label {
                required property string modelData
                required property int index

                x: Math.round(index * head.width / 7) + Theme.planHeadPadding
                y: Theme.planHeadVerticalPadding
                width: head.width / 7 - 2 * Theme.planHeadPadding
                text: modelData[0].toUpperCase() + modelData.slice(1, 3)
                size: Theme.f0
                weight: 600
                color: Theme.ink3
                elide: Text.ElideRight
                Accessible.role: Accessible.ColumnHeader
                Accessible.name: modelData
            }
        }
        Rectangle {
            y: Math.round(head.y + head.height) - head.y - 1
            width: parent.width
            height: 1
            color: Theme.line
        }
    }
    Item {
        id: grid

        // What the pointer carries, and over which day it is.
        property var carried: null
        property string over: ""

        function dayAt(point) {
            const at = mapFromItem(null, point.x, point.y)
            if (at.x < 0 || at.y < 0 || at.x >= width || at.y >= height) {
                return ""
            }
            const column = Math.floor(at.x * 7 / width)
            const row = Math.floor(at.y * root.weeks / height)
            return root.days[7 * row + column].id
        }
        function letGo() {
            carried = null
            over = ""
        }

        y: Math.round(head.y + head.height)
        width: parent.width
        height: parent.height - y
        Accessible.role: Accessible.Table
        Accessible.name: Agenda.today !== "" ? Agenda.monthName(root.months) : ""

        Repeater {
            id: cells

            // Always the same ones, so that the keyboard stays where it is.
            model: 42

            DayCell {
                id: cell

                required property int index
                readonly property int column: index % 7
                readonly property int row: Math.floor(index / 7)

                x: Math.round(column * grid.width / 7)
                y: Math.round(row * grid.height / root.weeks)
                width: Math.round((column + 1) * grid.width / 7) - x
                height: Math.round((row + 1) * grid.height / root.weeks) - y
                visible: row < root.weeks
                day: root.days[index]
                chosen: day.id === root.chosen
                wanted: grid.over === day.id && grid.carried?.day !== day.id
                firstColumn: column === 0
                lastColumn: column === 6
                lastRow: row === root.weeks - 1
                most: root.most
                // One stop for Tab: the chosen day, or the first one when it is in another month.
                focusPolicy: activeFocus || chosen || (index === 0 && !root.days.some(day => day.id === root.chosen))
                    ? Qt.StrongFocus : Qt.ClickFocus
                onClicked: root.dayChosen(day.id)
                onDoubleClicked: root.added(day.id)
                Keys.onReturnPressed: event => { if (!event.isAutoRepeat) root.added(day.id) }
                Keys.onEnterPressed: event => { if (!event.isAutoRepeat) root.added(day.id) }
                onPicked: item => root.picked(item)
                onTaken: (item, chip, point) => {
                    grid.carried = item
                    shadow.width = chip.width
                    shadow.grip = point
                }
                onCarried: point => {
                    const at = grid.mapFromItem(null, point.x, point.y)
                    shadow.x = at.x - shadow.grip.x
                    shadow.y = at.y - shadow.grip.y
                    grid.over = grid.dayAt(point)
                }
                onDropped: {
                    const { carried, over } = grid
                    grid.letGo()
                    if (carried && over !== "" && over !== carried.day) {
                        root.moved(carried, over)
                    }
                }
                onLost: grid.letGo()
            }
        }
    }
    // Over the days, and also over the head when the pointer leaves them.
    Loader {
        id: shadow

        property point grip

        parent: grid
        active: grid.carried !== null
        sourceComponent: EventChip {
            width: shadow.width
            entry: grid.carried
        }
    }
}
