pragma Singleton
import QtQml

// How the interface tells about energy, as design/Main.dc.html and design/Ajustes.dc.html do.
QtObject {
    // Of the computer. Empty without a battery.
    readonly property string battery: !Battery.present ? ""
        : Battery.full ? qsTr("Battery full") : Battery.charging ? qsTr("Battery at %1%, charging").arg(Battery.percent)
        : qsTr("Battery at %1%").arg(Battery.percent)
    readonly property string state: Battery.full ? qsTr("Charged") : Battery.charging ? qsTr("Charging") : qsTr("In use")
    // Until it is empty or full, when the computer knows it.
    readonly property string time: Battery.minutes === 0 ? ""
        : Battery.charging ? qsTr("%1 until it is full").arg(length(Battery.minutes)) : qsTr("%1 left").arg(length(Battery.minutes))

    function length(minutes) {
        const hours = Math.floor(minutes / 60)
        const rest = minutes % 60
        return hours === 0 ? qsTr("%n minute(s)", "", rest) : rest === 0 ? qsTr("%n hour(s)", "", hours) : qsTr("%1 h %2 min").arg(hours).arg(rest)
    }
    function mode(name) {
        return ({ balanced: qsTr("Balanced"), saver: qsTr("Saving"), performance: qsTr("Performance") })[name] ?? name
    }
}
