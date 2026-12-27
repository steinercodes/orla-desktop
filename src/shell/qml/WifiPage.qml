pragma ComponentBehavior: Bound
import QtQuick
import Orla
import Orla.Services

// The page of the wireless networks in the quick panel.
QuickPage {
    id: root

    // The page of this network in the settings.
    signal detailsRequested(id: string)

    readonly property wifiNetwork used: Network.current

    title: qsTr("Wi-Fi")
    foot: qsTr("Network settings")
    canSearch: Network.enabled
    searching: Network.scanning
    hasSwitch: Network.hasWifi && !Network.blocked
    on: Network.enabled
    onSearchRequested: Network.scan()
    onSwitched: on => Network.enabled = on

    QuickSection {
        title: qsTr("Current")
        visible: root.used.id !== ""

        QuickRow {
            width: parent.width
            text: root.used.name
            note: root.used.step !== "" ? NetworkNames.step(root.used.step) : qsTr("Connected, %1").arg(NetworkNames.band(root.used.band))
            symbol: NetworkNames.signal(root.used.level)
            on: root.used.step === ""
            busy: root.used.step !== ""
            // It can take long, and then the person may want to give up.
            action: root.used.step !== "" ? qsTr("Cancel") : qsTr("Leave")
            onActed: Network.leave()
            onClicked: root.detailsRequested(root.used.id)
        }
    }
    QuickSection {
        title: qsTr("Nearby")
        visible: Network.networkList.some(network => !network.current && network.level > 0)

        Repeater {
            // Nothing is made while nobody sees it.
            model: root.visible ? Network.networks : null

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
    Label {
        visible: text !== ""
        x: Theme.quickNotePadding
        width: parent.width - 2 * x
        text: !Network.available ? qsTr("The network service is not answering.")
            : Network.blocked ? qsTr("A key or a switch of this computer keeps the Wi-Fi off.")
            : AirplaneMode.on ? qsTr("The airplane mode is on. To turn on the Wi-Fi ends it.")
            : !Network.enabled ? qsTr("Turn it on to see the networks nearby.") : ""
        color: Theme.ink2
        wrapMode: Text.Wrap
    }
}
