import Orla.Settings

Section {
    name: "time"
    title: qsTr("Date and time")
    note: qsTr("How they are written")
    symbol: "clock"
    groups: [
        {
            title: qsTr("Now"),
            rows: [
                fact(Moment.time, Moment.date, Moment.zone)
            ]
        },
        {
            title: qsTr("Format"),
            rows: [
                toggle(qsTr("Clock of 24 hours"), "", Desktop.hours24, on => Desktop.hours24 = on),
                toggle(qsTr("Seconds in the bar"), "", Desktop.seconds, on => Desktop.seconds = on),
                toggle(qsTr("Date in the bar"), "", Desktop.barDate, on => Desktop.barDate = on),
                choice(qsTr("The week starts"), qsTr("In the calendar of the bar"), [[0, qsTr("On Sunday")], [1, qsTr("On Monday")]],
                    Desktop.weekStart, day => Desktop.weekStart = day)
            ]
        }
    ]
}
