pragma Singleton
import QtQml

// How the interface shows the networks: N.icon and N.word of design/orla-aparelhos.js, and what the simulation of the
// design does not have.
QtObject {
    id: root

    readonly property bool connected: Network.current.id !== "" && Network.current.step === ""
    // Of the wireless network, also without any.
    readonly property string symbol: !Network.enabled ? "wifiOff" : connected ? signal(Network.current.level) : "wifi"
    // For the bar, where no text says that there is no network. Empty without a service.
    readonly property string stateSymbol: {
        if (!Network.available) {
            return ""
        }
        return Network.current.id !== "" ? symbol : Network.cable === "connected" ? "globe" : "wifiOff"
    }
    // Under the name of the whole.
    readonly property string state: {
        if (!Network.available) {
            return qsTr("The service is not answering")
        }
        if (!Network.hasWifi) {
            return Network.cable === "connected" ? qsTr("Connected") : cable !== "" ? cable : qsTr("No network card")
        }
        if (AirplaneMode.on) {
            return qsTr("Airplane mode")
        }
        if (!Network.enabled) {
            return qsTr("Off")
        }
        return Network.current.step !== "" ? step(Network.current.step) : Network.current.id !== "" ? Network.current.name
            : Network.cable === "connected" ? qsTr("Wired network") : qsTr("Not connected")
    }
    readonly property string cable: {
        switch (Network.cable) {
        case "connected":
            return Network.cableRate > 0 ? qsTr("Connected, %1 Mb/s").arg(Network.cableRate) : qsTr("Connected")
        case "connecting":
            return qsTr("Connecting…")
        case "unplugged":
            return qsTr("Without a cable")
        default:
            return ""
        }
    }

    function signal(level) {
        return level > 2 ? "wifi" : level > 1 ? "wifi2" : "wifi1"
    }
    function strength(level) {
        return [qsTr("Out of reach"), qsTr("Weak signal"), qsTr("Fair signal"), qsTr("Good signal"), qsTr("Strong signal")][level]
    }
    function band(value) {
        return qsTr("%1 GHz").arg(value.replace(".", Qt.locale().decimalPoint))
    }
    function step(name) {
        return name === "checking" ? qsTr("Checking the network…") : name === "address" ? qsTr("Getting an address…") : qsTr("Connecting…")
    }
    function joined(name) {
        return qsTr("Connected to %1").arg(name)
    }
    function failure(name, reason) {
        switch (reason) {
        case "away":
            return qsTr("%1 is out of reach").arg(name)
        case "address":
            return qsTr("%1 did not give an address").arg(name)
        case "permission":
            return name === "" ? qsTr("The system does not allow you to change the network") : qsTr("The system does not allow you to change %1").arg(name)
        default:
            return name === "" ? qsTr("The network could not be changed") : qsTr("It was not possible to connect to %1").arg(name)
        }
    }
}
