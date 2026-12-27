pragma Singleton
import QtQml

// How the interface shows the Bluetooth devices, as design/orla-aparelhos.js does.
QtObject {
    readonly property string state: {
        if (!Bluetooth.available) {
            return qsTr("Not found")
        }
        if (AirplaneMode.on) {
            return qsTr("Airplane mode")
        }
        if (!Bluetooth.enabled) {
            return qsTr("Off")
        }
        return Bluetooth.connectedCount === 0 ? qsTr("None connected") : Bluetooth.connectedCount === 1 ? Bluetooth.connected.name
            : qsTr("%n device(s)", "", Bluetooth.connectedCount)
    }

    function symbol(kind) {
        return ({ headphones: "phones", speaker: "speaker", mouse: "mouse", keyboard: "keyboard", phone: "phone", game: "pad",
            computer: "screen" })[kind] ?? "bt"
    }
    function what(kind) {
        return ({ headphones: qsTr("Headphones"), speaker: qsTr("Speaker"), mouse: qsTr("Mouse"), keyboard: qsTr("Keyboard"),
            phone: qsTr("Phone"), game: qsTr("Game controller"), computer: qsTr("Computer") })[kind] ?? qsTr("Device")
    }
    function step(name) {
        return name === "pairing" ? qsTr("Pairing…") : qsTr("Connecting…")
    }
    function battery(percent) {
        return percent < 20 ? qsTr("Charge it soon") : percent > 80 ? qsTr("Full") : qsTr("Good")
    }
    // Which of these outputs or inputs belongs to the device. The sound server has its address in their names.
    function soundOf(list, address) {
        const wanted = address.replace(/[^0-9A-F]/gi, "").toUpperCase()
        return wanted === "" ? null : list.find(one => one.id.startsWith("bluez") && one.id.replace(/[^0-9A-F]/gi, "").toUpperCase().includes(wanted)) ?? null
    }
    function joined(name) {
        return qsTr("%1 connected").arg(name)
    }
    function failure(name, reason) {
        switch (reason) {
        case "away":
            return qsTr("%1 did not answer. See if it is on and near").arg(name)
        case "refused":
            return qsTr("%1 was not paired").arg(name)
        case "blocked":
            return qsTr("A key or another program keeps the Bluetooth off")
        default:
            return name === "" ? qsTr("The Bluetooth could not be changed") : qsTr("It was not possible to connect to %1").arg(name)
        }
    }
}
