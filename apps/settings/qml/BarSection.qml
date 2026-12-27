import Orla.Services
import Orla.Settings

Section {
    readonly property bool joined: Desktop.arrangement.barPosition === "off"

    name: "bar"
    title: qsTr("Bar")
    note: qsTr("Where it is and what it shows")
    symbol: "sliders"
    head: PreviewHead {}
    groups: [
        {
            title: "",
            rows: [
                choice(qsTr("Position"), "", [["top", qsTr("At the top")], ["bottom", qsTr("At the bottom")], ["off", qsTr("With the dock")]],
                    Desktop.arrangement.barPosition, position => Desktop.arrangement.barPosition = position),
                ...(joined ? [] : [choice(qsTr("Shape"), "", [["islands", qsTr("Islands")], ["float", qsTr("Floating")], ["full", qsTr("Whole")]],
                    Desktop.arrangement.barStyle, style => Desktop.arrangement.barStyle = style)])
            ]
        },
        {
            title: qsTr("What to show"),
            rows: [
                toggle(qsTr("Go and Window menus"), joined ? qsTr("Appears when the bar is apart from the dock") : "", Desktop.barMenus,
                    on => Desktop.barMenus = on),
                toggle(qsTr("Desktops"), qsTr("Click on a number, or turn the wheel, to change"), Desktop.barDesktops, on => Desktop.barDesktops = on),
                toggle(qsTr("Date"), qsTr("Beside the time"), Desktop.barDate, on => Desktop.barDate = on),
                toggle(qsTr("Seconds"), "", Desktop.seconds, on => Desktop.seconds = on),
                ...(Battery.present ? [toggle(qsTr("Battery percentage"), joined ? qsTr("Appears when the bar is apart from the dock") : "",
                    PowerPreferences.showPercent, on => PowerPreferences.showPercent = on)] : [])
            ]
        }
    ]
}
