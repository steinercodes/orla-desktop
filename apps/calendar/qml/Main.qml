pragma ComponentBehavior: Bound
import QtQuick
import Orla
import Orla.App
import Orla.Calendar
import Orla.Settings

// The window of the application: design/Calendario.dc.html.
AppWindow {
    id: root

    readonly property real side: Theme.planPadding - Theme.frameSide
    // The two sheets are one beside the other, or one below the other.
    readonly property bool wide: layout.width >= Theme.planMonthWidth + Theme.planGap + Theme.planSideWidth
    property string chosen: Agenda.today
    property bool editing: false

    function choose(day) {
        chosen = day
        month.show(day)
        if (editing) {
            form.setDay(day)
        }
    }
    // What the person is writing stays there, and then only its day is another one.
    function edit(item, day) {
        if (editing && form.isChanged) {
            choose(day)
            return
        }
        chosen = day
        editing = true
        form.begin(item, day)
    }
    // Back to the days, where the keyboard goes on.
    function finish() {
        const button = activeFocusItem as Button
        editing = false
        month.takeKeyboard(button && !button.visualFocus ? Qt.OtherFocusReason : Qt.TabFocusReason)
    }
    function undo() {
        const day = Events.undo()
        if (day !== "") {
            choose(day)
            message.say(qsTr("Undone"))
        }
    }
    function goOn(days) {
        choose(Agenda.daysAfter(chosen, days))
        month.takeKeyboard(Qt.TabFocusReason)
    }

    title: qsTr("Calendar")
    // Of dados/aplicativos.json.
    preferredSize: Qt.size(900, 610)
    minimumWidth: 420 - 2 * Theme.frameSide
    minimumHeight: 420 - Theme.frameTop - Theme.frameSide
    onRequested: arguments => {
        const [day] = arguments
        // Without a day it only comes to the front, and so it does in the middle of what the person is writing.
        if (day !== undefined && !(editing && form.isChanged)) {
            editing = false
            choose(DayText.dayText(day) !== "" ? day : Agenda.today)
            month.takeKeyboard(Qt.OtherFocusReason)
        }
    }
    Component.onCompleted: month.takeKeyboard(Qt.OtherFocusReason)

    FocusScope {
        id: keys

        anchors.fill: parent
        focus: true
        Keys.onPressed: event => {
            // The fields have their own use for the keys.
            if (root.editing || event.modifiers & (Qt.AltModifier | Qt.ControlModifier | Qt.MetaModifier)) {
                return
            }
            const steps = { [Qt.Key_Left]: -1, [Qt.Key_Right]: 1, [Qt.Key_Up]: -7, [Qt.Key_Down]: 7 }[event.key]
            event.accepted = true
            if (steps !== undefined) {
                root.goOn(steps)
            } else if (event.key === Qt.Key_PageUp || event.key === Qt.Key_PageDown) {
                month.months += event.key === Qt.Key_PageUp ? -1 : 1
            } else if (event.key === Qt.Key_N && !event.isAutoRepeat) {
                root.edit(null, root.chosen)
            } else {
                event.accepted = false
            }
        }

        Page {
            id: page

            readonly property real room: height - topPadding - bottomPadding

            anchors.fill: parent
            topPadding: Theme.contentLine
            bottomPadding: root.side
            sidePadding: root.side
            maximumWidth: Infinity

            Item {
                id: layout

                // One beside the other.
                readonly property int wholeHeight: Math.max(month.leastHeight, page.room)
                // What is left over goes to both, when they are one below the other.
                readonly property real rest: Math.max(0, page.room - Theme.planGap - month.leastHeight - sideLeast) / 2
                readonly property real sideLeast: Math.max(Theme.planSideHeight, root.editing ? form.leastHeight : list.wholeHeight)

                width: parent.width
                height: root.wide ? wholeHeight : month.height + Theme.planGap + side.height

                MonthSheet {
                    id: month

                    width: root.wide ? side.x - Theme.planGap : parent.width
                    height: root.wide ? layout.wholeHeight : Math.round(leastHeight + layout.rest)
                    firstDay: Desktop.weekStart
                    chosen: root.chosen
                    spreads: !root.wide
                    trouble: Events.problem === Events.Damaged
                        ? qsTr("Part of the file of the events could not be read. The next change keeps a copy of it beside.")
                        : Events.problem === Events.Unreadable
                            ? qsTr("The file of the events cannot be read. Nothing is stored for now.") : ""
                    onDayChosen: day => root.choose(day)
                    onAdded: day => root.edit(null, day)
                    onPicked: item => root.edit(item, item.day)
                    onMoved: (item, day) => {
                        // The form goes with its own event, and stays with its day when it is about another one.
                        if (Events.move(item.id, day) && (!root.editing || form.event === item.id)) {
                            root.choose(day)
                        }
                    }
                }
                ContentSheet {
                    id: side

                    x: root.wide ? parent.width - width : 0
                    y: root.wide ? 0 : month.height + Theme.planGap
                    width: root.wide ? Theme.planSideWidth : parent.width
                    height: root.wide ? layout.wholeHeight : Math.round(layout.sideLeast + layout.rest)

                    DayList {
                        id: list

                        anchors.fill: parent
                        visible: !root.editing
                        day: root.chosen
                        onAdded: root.edit(null, root.chosen)
                        onPicked: item => root.edit(item, item.day)
                    }
                    EventForm {
                        id: form

                        anchors.fill: parent
                        visible: root.editing
                        onDayWritten: day => root.choose(day)
                        onCancelled: root.finish()
                        onRemoved: {
                            // It may be gone already, by another program.
                            if (Events.named(event).id === "" || Events.remove(event)) {
                                root.finish()
                                message.say(qsTr("Event deleted. Ctrl+Z brings it back."))
                            }
                        }
                        onSaved: (title, day, time, color) => {
                            const isNew = Events.named(event).id === ""
                            if (isNew ? Events.add(title, day, time, color) : Events.change(event, title, day, time, color)) {
                                root.choose(day)
                                root.finish()
                                message.say(isNew ? qsTr("Event created") : qsTr("Event changed"))
                            }
                        }
                    }
                }
            }
        }
    }
    Shortcut {
        sequences: [StandardKey.Undo]
        enabled: !root.editing
        onActivated: root.undo()
    }
    Shortcut {
        sequences: [StandardKey.New]
        enabled: !root.editing
        onActivated: root.edit(null, root.chosen)
    }
    Connections {
        target: Events
        function onSaveFailed() { message.say(qsTr("The change could not be saved")) }
    }
    AppMessage { id: message }
}
