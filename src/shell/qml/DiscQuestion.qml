import QtQml
import Orla.Services

// The password of a disc that is encrypted. UDisks2 wants it.
Question {
    id: root

    property string disc: Discs.lockedName
    property bool wrong: Discs.wrong
    readonly property Connections source: Connections {
        target: Discs
        function onAsked() {
            if (!Discs.checking) {
                root.renewed()
            }
        }
    }

    asks: Discs.locked !== ""
    title: qsTr("Open %1").arg(disc)
    text: qsTr("This disc is protected. Orla does not keep its password.")
    confirmation: qsTr("Open")
    writes: true
    secret: true
    checking: Discs.checking
    label: qsTr("Password of the disc")
    problem: wrong ? qsTr("This password did not work. Check it and try again") : ""
    longest: 512
    onAccepted: text => Discs.unlock(text)
    onRefused: Discs.giveUp()

    function check(written) {
        return written === "" ? qsTr("Write the password") : ""
    }
}
