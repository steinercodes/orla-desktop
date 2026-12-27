import QtQml
import Orla.Services

// The code of a Bluetooth device, as pair() of design/orla-aparelhos.js, and the other kinds that real devices have.
Question {
    id: root

    // One of PairingQuestions.
    property string kind: PairingQuestions.kind
    property string device: PairingQuestions.device
    property string passkey: PairingQuestions.code
    readonly property Connections source: Connections {
        target: PairingQuestions
        function onChanged() { root.renewed() }
    }

    asks: kind !== ""
    title: kind === "allow" ? qsTr("Allow %1 to connect?").arg(device) : qsTr("Pair with %1?").arg(device)
    text: {
        switch (kind) {
        case "compare":
            return qsTr("See if the same code appears on the device.")
        case "show":
            return qsTr("Write this code on the device, and then press Enter on it.")
        case "write":
            return qsTr("Write here the code that appears on the device.")
        case "allow":
            return qsTr("Only allow it when it is yours and you are connecting it now.")
        default:
            return ""
        }
    }
    // Six digits are easier to read as twice three.
    code: kind === "compare" || kind === "show" ? passkey.replace(/^(\d{3})(\d{3})$/, "$1 $2") : ""
    confirmation: {
        switch (kind) {
        case "compare":
            return qsTr("It is the same code")
        case "write":
            return qsTr("Pair")
        case "allow":
            return qsTr("Allow")
        default:
            return ""
        }
    }
    // Any device around may ask this, also when nobody is connecting one.
    cautious: kind === "allow"
    writes: kind === "write"
    label: qsTr("Code")
    digits: PairingQuestions.numeric
    longest: digits ? 6 : 16
    onAccepted: text => PairingQuestions.accept(text)
    onRefused: PairingQuestions.refuse()

    function check(written) {
        return written.trim() === "" ? qsTr("Write the code of the device") : ""
    }
}
