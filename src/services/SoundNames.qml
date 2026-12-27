pragma Singleton
import QtQml

// How the interface shows the sound: when Orla makes one, the symbol of each device, and where the device is.
QtObject {
    // When Orla makes a sound, and which ones: those of Sound.play().
    readonly property var moments: [
        { title: qsTr("A notice arrives"), effects: ["notice"] },
        { title: qsTr("A window opens"), effects: ["open"] },
        { title: qsTr("You enter or unlock"), effects: ["enter"] },
        { title: qsTr("Wrong password at the lock"), effects: ["refused"] },
        { title: qsTr("Something goes to the trash"), effects: ["trash"] },
        { title: qsTr("The volume changes"), effects: ["volume"] },
        { title: qsTr("A Bluetooth device connects or leaves"), effects: ["link", "unlink"] },
        { title: qsTr("The timer ends"), effects: ["alarm"] }
    ]

    // Why nothing would be heard now, or empty.
    readonly property string silence: Sound.muted ? qsTr("The sound is muted") : Sound.volume === 0 ? qsTr("The volume is at 0%")
        : Sound.effectsVolume === 0 ? qsTr("The volume of notices and system is at 0%") : ""

    function output(kind) {
        return ({ headphones: "phones", bluetooth: "phones", screen: "screen", usb: "speaker", network: "speaker" })[kind] ?? "vol"
    }
    function input(kind) {
        return kind === "headphones" || kind === "bluetooth" ? "phones" : "mic"
    }
    function place(kind) {
        switch (kind) {
        case "computer":
        case "headphones":
            return qsTr("Of this computer")
        case "screen":
            return qsTr("Through the video cable")
        case "usb":
            return qsTr("By USB")
        case "bluetooth":
            return qsTr("By Bluetooth")
        case "network":
            return qsTr("Through the network")
        default:
            return ""
        }
    }
    // Of an output with its volume: volIcon() of design/orla-aparelhos.js.
    function volume(device) {
        const percent = device.muted ? 0 : device.volume
        return percent === 0 ? "mute" : output(device.kind) === "phones" ? "phones" : percent < 45 ? "volLow" : "vol"
    }
}
