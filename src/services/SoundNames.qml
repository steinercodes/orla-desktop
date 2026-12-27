pragma Singleton
import QtQml

// How the interface shows the sound: the symbol of each device, and where the device is.
QtObject {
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
