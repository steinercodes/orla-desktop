import QtQml
import Orla.Services

// The password of a wireless network, as ask() of design/orla-aparelhos.js. NetworkManager wants it.
Question {
    id: root

    property string network: NetworkSecrets.network
    property bool wrong: NetworkSecrets.wrong
    property int shortest: NetworkSecrets.shortest
    readonly property Connections source: Connections {
        target: NetworkSecrets
        function onChanged() { root.renewed() }
    }

    asks: network !== ""
    title: qsTr("Join %1").arg(network)
    confirmation: qsTr("Connect")
    writes: true
    secret: true
    label: qsTr("Password of the network")
    problem: wrong ? qsTr("This password did not work. Check it and try again") : ""
    onAccepted: text => NetworkSecrets.answer(text)
    onRefused: NetworkSecrets.refuse()

    function check(written) {
        return written.length < shortest ? qsTr("Use at least %n letter(s) or number(s)", "", shortest) : ""
    }
}
