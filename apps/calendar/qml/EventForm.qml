pragma ComponentBehavior: Bound
import QtQuick
import Orla
import Orla.App
import Orla.Calendar
import Orla.Settings

// A new event, or one to change: the form of design/Calendario.dc.html. The month beside it also chooses the day.
FocusScope {
    id: root

    // The one that it changes, or empty for a new one.
    property string event: ""
    // As AgendaItem has them. What the person wrote is in the fields until it is right.
    property string day: ""
    // The one that the month gave. It tells the year of a day that is written without it, and not what is half written:
    // on the way from "27/12/2026" to "27/12" there is "27/12/20".
    property string around: ""
    property string color: names[0]
    property var before: ({})
    // The person wrote something that would be lost. Of a new event, the day and the color are not worth keeping.
    readonly property bool isChanged: titleField.text !== before.title || DayText.readTime(timeField.text) !== before.time
        || (event !== "" && (day !== before.day || color !== before.color))
    readonly property list<string> names: ["mare", "coral", "sol", "mata", "ceu", "ameixa"]
    // With everything in sight.
    readonly property int leastHeight: form.height + 2 * Theme.planFormGap + buttons.height + 2 * Theme.planFormPadding

    signal saved(title: string, day: string, time: string, color: string)
    signal removed()
    signal cancelled()
    // The person wrote another day.
    signal dayWritten(day: string)

    function begin(item, day) {
        event = item?.id ?? ""
        before = { title: item?.title ?? "", day: day, time: item?.time ?? "", color: item?.color ?? names[0] }
        titleField.text = before.title
        timeField.text = DayText.timeText(before.time, Desktop.hours24)
        color = before.color
        titleField.error = dayField.error = timeField.error = ""
        page.contentY = 0
        setDay(day)
        titleField.forceActiveFocus(Qt.TabFocusReason)
    }
    // From the month.
    function setDay(day) {
        root.day = around = day
        dayField.text = DayText.dayText(day)
        dayField.error = ""
    }
    function save() {
        const day = DayText.readDay(dayField.text, around)
        const time = DayText.readTime(timeField.text)
        titleField.error = titleField.text.trim() === "" ? qsTr("Give the event a title") : ""
        dayField.error = day === "" ? qsTr("Write day, month and year, as in 24/12/2026") : ""
        timeField.error = time === "" && timeField.text.trim() !== "" ? qsTr("Write the hour and the minutes, as in 15:30") : ""
        const wrong = [titleField, dayField, timeField].find(field => field.error !== "")
        if (wrong) {
            wrong.forceActiveFocus(Qt.TabFocusReason)
            wrong.selectAll()
        } else {
            saved(titleField.text, day, time, color)
        }
    }
    function moveDay(days) {
        const day = DayText.readDay(dayField.text, around)
        if (day !== "") {
            dayWritten(Agenda.daysAfter(day, days))
        }
    }
    function moveTime(minutes) {
        const time = DayText.readTime(timeField.text)
        timeField.error = ""
        timeField.text = DayText.timeText(time === "" ? "12:00" : DayText.movedTime(time, minutes), Desktop.hours24)
    }

    Keys.onEscapePressed: cancelled()

    component Caption: Label {
        size: Theme.f1
        color: Theme.ink2
        Accessible.ignored: true
    }

    Page {
        id: page

        anchors.fill: parent
        topPadding: Theme.planFormPadding
        bottomPadding: Theme.planFormPadding
        sidePadding: Theme.planFormPadding
        spacing: 0

        TextColumn {
            id: form

            width: parent.width
            spacing: Theme.planFormGap

            Label {
                text: root.event === "" ? qsTr("New event") : qsTr("Change the event")
                size: Theme.f3
                weight: 650
                Accessible.role: Accessible.Heading
            }
            TextColumn {
                width: parent.width
                spacing: Theme.planLabelGap

                Caption { text: qsTr("Title") }
                TextField {
                    id: titleField

                    width: parent.width
                    focus: true
                    label: qsTr("Title")
                    placeholder: qsTr("Coffee with the team")
                    maximumLength: 500 // As EventFile::longestTitle.
                    onEdited: error = ""
                    onAccepted: root.save()
                }
            }
            TextColumn {
                width: parent.width
                spacing: Theme.planLabelGap

                Caption { text: qsTr("Date") }
                TextField {
                    id: dayField

                    width: parent.width
                    label: qsTr("Date")
                    placeholder: qsTr("dd/mm/yyyy")
                    maximumLength: 20
                    onEdited: {
                        const day = DayText.readDay(text, root.around)
                        if (day !== "") {
                            error = ""
                            root.day = day
                        }
                    }
                    onAccepted: root.save()
                    onActiveFocusChanged: {
                        // Whole, once the person leaves it.
                        if (!activeFocus && DayText.readDay(text, root.around) !== "") {
                            root.dayWritten(root.day)
                        }
                    }
                    Keys.onUpPressed: root.moveDay(1)
                    Keys.onDownPressed: root.moveDay(-1)
                }
            }
            TextColumn {
                width: parent.width
                spacing: Theme.planLabelGap

                Caption { text: qsTr("Time") }
                TextField {
                    id: timeField

                    width: parent.width
                    label: qsTr("Time")
                    placeholder: "--:--"
                    maximumLength: 20
                    onEdited: error = ""
                    onAccepted: root.save()
                    onActiveFocusChanged: {
                        const time = DayText.readTime(text)
                        if (!activeFocus && time !== "") {
                            text = DayText.timeText(time, Desktop.hours24)
                        }
                    }
                    Keys.onUpPressed: root.moveTime(5)
                    Keys.onDownPressed: root.moveTime(-5)
                }
                Label {
                    width: parent.width
                    text: qsTr("Leave it empty for the whole day. With a time, you get a notice.")
                    size: Theme.f0
                    color: Theme.ink3
                    wrapMode: Text.Wrap
                }
            }
            TextColumn {
                width: parent.width
                spacing: Theme.planColorLabelGap

                Caption { text: qsTr("Color") }
                Row {
                    id: colors

                    function go(step) {
                        const next = children[Array.from(children).findIndex(swatch => swatch.activeFocus) + step] as Swatch
                        if (next) {
                            next.forceActiveFocus(Qt.TabFocusReason)
                        }
                    }

                    height: Theme.planColorSize
                    spacing: Theme.planColorSpacing
                    Accessible.role: Accessible.Grouping
                    Accessible.name: qsTr("Color")
                    Keys.onLeftPressed: go(-1)
                    Keys.onRightPressed: go(1)

                    Repeater {
                        model: root.names

                        Swatch {
                            required property string modelData

                            size: Theme.planColorSize
                            ringColor: Theme.ink2
                            grows: false
                            text: Theme.accents[modelData].name
                            tone: Theme.accentColor(modelData)
                            checked: root.color === modelData
                            onClicked: root.color = modelData
                        }
                    }
                }
            }
        }
        // The buttons are at the end of the sheet when there is room.
        Item {
            readonly property real room: page.height - page.topPadding - page.bottomPadding - form.height

            width: parent.width
            height: Math.max(room, 2 * Theme.planFormGap + buttons.height)

            Row {
                id: buttons

                readonly property real each: (parent.width - (erase.visible ? erase.width + spacing : 0) - spacing) / 2

                y: parent.height - height
                spacing: Theme.planButtonSpacing

                IconButton {
                    id: erase

                    visible: root.event !== ""
                    implicitWidth: Theme.controlHeight
                    implicitHeight: Theme.controlHeight
                    symbol: "trash"
                    danger: true
                    text: qsTr("Delete the event")
                    onClicked: root.removed()
                }
                Button {
                    width: buttons.each
                    text: qsTr("Cancel")
                    onClicked: root.cancelled()
                }
                Button {
                    width: buttons.each
                    primary: true
                    text: qsTr("Save")
                    onClicked: root.save()
                }
            }
        }
    }
}
