pragma ComponentBehavior: Bound
import QtQuick
import Orla
import Orla.Services
import Orla.Shell

// The wireless networks. The password is asked by the same question as always.
WelcomePage {
    id: root

    readonly property wifiNetwork used: Network.current

    title: qsTr("Connect to the internet")
    note: qsTr("Choose a network. Without one, Orla works in the same way, and you can do this later.")
    onHereChanged: {
        if (here && Network.enabled) {
            Network.scan()
        }
    }

    QuickSection {
        visible: !Network.enabled

        QuickRow {
            width: parent.width
            text: qsTr("Wi-Fi")
            note: AirplaneMode.on ? qsTr("The airplane mode is on. To turn on the Wi-Fi ends it.") : qsTr("Off")
            symbol: "wifiOff"
            action: qsTr("Turn on")
            onActed: Network.enabled = true
            onClicked: Network.enabled = true
        }
    }
    QuickSection {
        visible: root.used.id !== ""

        QuickRow {
            width: parent.width
            text: root.used.name
            note: root.used.step !== "" ? NetworkNames.step(root.used.step) : qsTr("Connected, %1").arg(NetworkNames.band(root.used.band))
            symbol: NetworkNames.signal(root.used.level)
            on: root.used.step === ""
            busy: root.used.step !== ""
            acts: false
            action: root.used.step !== "" ? qsTr("Cancel") : qsTr("Leave")
            onActed: Network.leave()
        }
    }
    QuickSection {
        title: qsTr("Nearby")
        visible: Network.networkList.some(network => !network.current && network.level > 0)

        Repeater {
            model: root.here ? Network.networks : null

            QuickRow {
                required property wifiNetwork entry
                readonly property bool foreign: entry.access === "other" && !entry.saved

                visible: !entry.current && entry.level > 0
                width: parent?.width ?? 0
                text: entry.name
                note: entry.saved ? qsTr("Saved") : entry.access === "open" ? qsTr("Open") : foreign ? qsTr("It needs another program") : ""
                symbol: NetworkNames.signal(entry.level)
                locked: entry.access !== "open"
                acts: !foreign
                onClicked: Network.join(entry.id)
            }
        }
    }
    Row {
        visible: Network.enabled && Network.scanning
        spacing: Theme.buttonGap

        Spinner { anchors.verticalCenter: parent.verticalCenter }
        Label {
            anchors.verticalCenter: parent.verticalCenter
            text: qsTr("Looking for networks…")
            color: Theme.ink2
        }
    }
}
