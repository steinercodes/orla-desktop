pragma ComponentBehavior: Bound
import QtQuick
import Orla
import Orla.Services

// The page of the Bluetooth devices in the quick panel.
QuickPage {
    id: root

    // The page of this device in the settings.
    signal detailsRequested(id: string)

    title: qsTr("Bluetooth")
    foot: qsTr("Bluetooth settings")
    canSearch: Bluetooth.enabled
    searching: Bluetooth.searching
    hasSwitch: Bluetooth.available
    on: Bluetooth.enabled
    onSearchRequested: Bluetooth.search()
    onSwitched: on => Bluetooth.enabled = on

    component Device: QuickRow {
        id: row

        required property bluetoothDevice entry

        width: parent?.width ?? 0
        text: entry.name
        note: entry.step !== "" ? BluetoothNames.step(entry.step)
            : entry.connected ? (entry.battery >= 0 ? qsTr("%1% of battery").arg(entry.battery) : qsTr("Connected"))
            : entry.saved ? qsTr("Disconnected") : BluetoothNames.what(entry.kind)
        symbol: BluetoothNames.symbol(entry.kind)
        on: entry.connected
        busy: entry.step !== ""
        action: entry.connected && entry.step === "" ? qsTr("Disconnect") : ""
        onActed: Bluetooth.disconnectFrom(entry.id)
        onClicked: {
            if (entry.connected) {
                root.detailsRequested(entry.id)
            } else {
                Bluetooth.connectTo(entry.id)
            }
        }
    }

    QuickSection {
        title: qsTr("Your devices")
        visible: Bluetooth.enabled && Bluetooth.deviceList.some(device => device.saved)

        Repeater {
            model: root.visible ? Bluetooth.devices : null

            Device { visible: entry.saved }
        }
    }
    QuickSection {
        title: Bluetooth.searching ? qsTr("Searching…") : qsTr("Nearby")
        visible: Bluetooth.enabled && Bluetooth.deviceList.some(device => !device.saved)

        Repeater {
            model: root.visible ? Bluetooth.devices : null

            Device { visible: !entry.saved }
        }
    }
    Label {
        visible: text !== ""
        x: Theme.quickNotePadding
        width: parent.width - 2 * x
        text: !Bluetooth.available ? qsTr("This computer has no Bluetooth, or its service is not answering.")
            : !Bluetooth.enabled ? qsTr("Turn it on to use headphones, speakers, a mouse or a keyboard.")
            : Bluetooth.deviceList.length === 0 ? qsTr("Press search to find devices.") : ""
        color: Theme.ink2
        wrapMode: Text.Wrap
    }
}
