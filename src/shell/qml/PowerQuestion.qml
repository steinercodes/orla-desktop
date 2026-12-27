import QtQml
import Orla.Services
import Orla.Shell

// Before the computer restarts or turns off: askPower() of design/Main.dc.html. That one only ended a page of the web, and
// this one says what happens to the work of the person.
Question {
    id: root

    property int action: Departure.action
    property var blocks: Departure.blocks
    readonly property bool restarts: action === PowerActions.Restart
    readonly property bool suspends: action === PowerActions.Suspend
    readonly property Connections source: Connections {
        target: Departure
        function onChanged() { root.renewed() }
    }

    asks: Departure.asking
    title: blocks.length > 0
        ? (suspends ? qsTr("The computer cannot be suspended now") : restarts ? qsTr("The computer cannot restart now") : qsTr("The computer cannot be turned off now"))
        : restarts ? qsTr("Restart the computer?") : qsTr("Turn the computer off?")
    text: blocks.length > 0 ? qsTr("Wait until these programs finish, or close them, and try again.")
        : Shell.hasWindows ? qsTr("The open windows will be closed. Save what is open in them first.") : ""
    facts: blocks.map(block => ({ name: block.who, value: block.why }))
    confirmation: blocks.length > 0 ? "" : restarts ? qsTr("Restart") : qsTr("Turn off")
    refusal: blocks.length > 0 ? qsTr("Close") : qsTr("Cancel")
    onAccepted: Departure.confirm()
    onRefused: Departure.giveUp()
}
