pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Orla
import Orla.Calendar

// A day of the month: .cday in design/Calendario.dc.html.
T.AbstractButton {
    id: root

    required property calendarDay day
    required property bool chosen
    // An event of another day would come here.
    property bool wanted: false
    property bool firstColumn: false
    property bool lastColumn: false
    property bool lastRow: false
    // As many as the design shows. When they do not fit, the rest is only counted.
    required property int most
    readonly property list<agendaItem> items: Agenda.today !== "" ? Agenda.items(day.id) : []
    readonly property int shown: {
        const step = Theme.f0 * Theme.planItemLeading + 2 * Theme.planItemVerticalPadding + Theme.planItemGap
        // Three of them just fit in the first size of the window, without the space at the end.
        const room = height - 2 - Theme.planDayPadding - number.height
        const fits = space => Math.max(0, Math.floor(space / step + .01))
        return items.length <= Math.min(most, fits(room)) ? items.length
            : Math.min(most, fits(room - Theme.f0 * Theme.pageLeading - Theme.planItemGap))
    }

    signal picked(item: agendaItem)
    signal taken(item: agendaItem, chip: Item, point: point)
    signal carried(point: point)
    signal dropped()
    signal lost()

    hoverEnabled: true
    text: day.text
    checked: chosen
    Accessible.role: Accessible.Cell
    Accessible.name: day.today ? qsTr("%1, today").arg(text) : text
    Accessible.selected: chosen
    Accessible.onPressAction: click()

    background: Rectangle {
        // The last ones end in the corners of the sheet.
        bottomLeftRadius: root.lastRow && root.firstColumn ? Theme.sheetRadius : 0
        bottomRightRadius: root.lastRow && root.lastColumn ? Theme.sheetRadius : 0
        color: root.wanted ? Theme.selection2 : root.hovered ? Theme.fill : root.chosen ? Theme.selection
            : root.day.inMonth ? Qt.alpha(Theme.fill, 0) : Theme.sunk

        Behavior on color {
            enabled: Theme.motionEnabled
            ColorTransition {}
        }
        Rectangle {
            visible: !root.lastColumn
            x: parent.width - 1
            width: 1
            height: parent.height
            color: Theme.line
        }
        Rectangle {
            visible: !root.lastRow
            y: parent.height - 1
            width: parent.width
            height: 1
            color: Theme.line
        }
        Rectangle {
            anchors.fill: parent
            visible: root.wanted
            radius: Theme.planDropRadius
            color: "transparent"
            border.width: Theme.planDropLine
            border.color: Theme.accent
        }
        FocusRing {
            byKeyboard: root.visualFocus
            focused: root.activeFocus
            inset: true
        }
    }
    contentItem: Item {
        clip: true

        Rectangle {
            id: number

            x: Theme.planDayPadding
            y: Theme.planDayPadding
            width: Math.max(Theme.planNumberSize, digits.implicitWidth + 2 * Theme.planDayPadding)
            height: Math.max(Theme.planNumberSize, digits.implicitHeight)
            radius: height / 2
            color: root.day.today ? Theme.accent : "transparent"

            Label {
                id: digits

                x: Math.round((parent.width - width) / 2)
                y: Math.round((parent.height - height) / 2)
                text: root.day.number
                size: Theme.f1
                weight: root.day.today ? 700 : 500
                color: root.day.today ? Theme.accentInk : root.day.inMonth ? Theme.ink : Theme.ink3
                tabularDigits: true
                Accessible.ignored: true
            }
        }
        TextColumn {
            x: Theme.planDayPadding
            y: number.y + number.height + Theme.planItemGap
            width: root.width - 1 - 2 * x
            spacing: Theme.planItemGap

            Repeater {
                model: root.items.slice(0, root.shown)

                EventChip {
                    id: chip

                    required property agendaItem modelData

                    width: parent?.width ?? 0
                    entry: modelData

                    MouseArea {
                        id: hand

                        property point start
                        property bool carries: false

                        anchors.fill: parent
                        enabled: !chip.entry.holiday
                        cursorShape: carries ? Qt.ClosedHandCursor : Qt.OpenHandCursor
                        preventStealing: true
                        Accessible.ignored: true
                        onPressed: mouse => {
                            start = Qt.point(mouse.x, mouse.y)
                            carries = false
                        }
                        onPositionChanged: mouse => {
                            if (!carries && Math.hypot(mouse.x - start.x, mouse.y - start.y) >= Theme.planDragStep) {
                                carries = true
                                root.taken(chip.entry, chip, start)
                            }
                            if (carries) {
                                root.carried(mapToItem(null, mouse.x, mouse.y))
                            }
                        }
                        onReleased: {
                            if (carries) {
                                carries = false
                                root.dropped()
                            } else {
                                root.picked(chip.entry)
                            }
                        }
                        onCanceled: {
                            carries = false
                            root.lost()
                        }
                        // The events may change while the pointer holds one.
                        Component.onDestruction: {
                            if (carries) {
                                root.lost()
                            }
                        }
                    }
                }
            }
            Item {
                readonly property real exactHeight: rest.exactHeight

                visible: root.items.length > root.shown
                width: parent.width
                height: rest.height

                Label {
                    id: rest

                    x: Theme.planMoreOffset
                    width: parent.width - x
                    text: qsTr("%n more", "", root.items.length - root.shown)
                    size: Theme.f0
                    color: Theme.ink3
                    elide: Text.ElideRight
                    Accessible.ignored: true
                }
            }
        }
    }
}
