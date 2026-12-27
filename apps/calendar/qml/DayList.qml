pragma ComponentBehavior: Bound
import QtQuick
import Orla
import Orla.Calendar

// The chosen day and what it has: the second sheet of design/Calendario.dc.html.
FocusScope {
    id: root

    required property string day
    readonly property list<agendaItem> items: Agenda.today !== "" ? Agenda.items(day) : []
    // With everything in sight.
    readonly property int wholeHeight: list.y + list.contentHeight + add.height + 2 * Theme.planListPadding

    signal added()
    signal picked(item: agendaItem)

    TextColumn {
        id: head

        x: Theme.planSidePadding
        y: Theme.planSideTop
        width: parent.width - 2 * x
        spacing: Theme.planDayTextGap

        Label {
            text: Number(root.day.slice(8))
            size: Theme.planDaySize
            weight: 300
            leading: 1
            letterSpacing: Theme.planDaySpacing
            tabularDigits: true
            Accessible.ignored: true
        }
        Label {
            width: parent.width
            text: Agenda.today !== "" ? Agenda.dayHeading(root.day) : ""
            color: Theme.ink2
            elide: Text.ElideRight
            Accessible.role: Accessible.Heading
            Accessible.name: Agenda.today !== "" ? Agenda.dayName(root.day) : ""
        }
    }
    Flickable {
        id: list

        y: head.y + Math.round(head.exactHeight) + Theme.planSideBottom
        width: parent.width
        height: add.y - Theme.planListPadding - y
        contentHeight: Math.ceil(Math.max(rows.exactHeight, free.visible ? free.y + free.height : 0)) + 2 * Theme.planListTop
        boundsBehavior: Flickable.StopAtBounds
        interactive: contentHeight > height
        clip: interactive
        ScrollBar.vertical: ScrollBar { near: hover.hovered }

        HoverHandler { id: hover }
        TextColumn {
            id: rows

            x: Theme.planListPadding
            y: Theme.planListTop
            width: parent.width - 2 * x

            Repeater {
                model: root.items

                EventRow {
                    id: row

                    required property agendaItem modelData

                    width: rows.width
                    entry: modelData
                    onClicked: {
                        if (!entry.holiday) {
                            root.picked(entry)
                        }
                    }
                    // The keyboard may reach one that is out of sight.
                    onActiveFocusChanged: {
                        if (activeFocus) {
                            const from = y + rows.y
                            list.contentY = Math.max(Math.min(list.contentY, from - Theme.planListTop), from + height + Theme.planListTop - list.height)
                        }
                    }
                }
            }
        }
        Label {
            id: free

            visible: root.items.length === 0
            x: 2 * Theme.planListPadding
            y: Theme.planListTop + Theme.planFreeOffset
            width: parent.width - 2 * x
            text: qsTr("A free day. Double-click any date to write something down.")
            color: Theme.ink3
            wrapMode: Text.Wrap
        }
    }
    Button {
        id: add

        x: Theme.planListPadding
        y: parent.height - height - Theme.planListPadding
        width: parent.width - 2 * x
        primary: true
        symbol: "plus"
        text: qsTr("New event")
        onClicked: root.added()
    }
}
