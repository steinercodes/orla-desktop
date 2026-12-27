import QtQml
import Orla
import Orla.Services

// What the login shows around the question, with the names of LockContent in src/lock/reader. There is no session yet, so
// there are no notices, no event and no music.
QtObject {
    id: root

    property var trouble: ({ number: 0, title: "", text: "" })
    property bool looking: false
    readonly property var notices: []
    readonly property int unread: 0
    readonly property var next: ({})
    readonly property var media: ({})
    readonly property bool hasWindows: false
    readonly property var indicators: [
        ...(NetworkNames.stateSymbol !== "" ? [{ symbol: NetworkNames.stateSymbol, text: "", name: NetworkNames.state }] : []),
        ...(Bluetooth.enabled ? [{ symbol: "bt", text: "", name: qsTr("Bluetooth is on") }] : []),
        ...(Battery.present ? [{ symbol: "", text: qsTr("%1%").arg(Battery.percent), name: PowerNames.battery }] : [])
    ]
    readonly property var names: ({ suspend: PowerActions.Suspend, restart: PowerActions.Restart, turnOff: PowerActions.TurnOff })
    readonly property var actions: [
        ...(PowerActions.canSuspend ? ["suspend"] : []),
        ...(PowerActions.canRestart ? ["restart"] : []),
        ...(PowerActions.canTurnOff ? ["turnOff"] : [])
    ]

    // The person already confirmed it.
    function act(action) {
        if (actions.includes(action)) {
            looking = true
            PowerActions.look(names[action])
        }
    }
    function tell(title, text) {
        trouble = { number: trouble.number + 1, title: title, text: text }
    }

    property Connections power: Connections {
        target: PowerActions
        function onBlocksFound(action, blocks) {
            if (!root.looking) {
                return
            }
            root.looking = false
            if (blocks.length > 0) {
                root.tell(qsTr("The computer is busy"), blocks.map(block => qsTr("%1: %2").arg(block.who).arg(block.why)).join(". "))
            } else {
                PowerActions.run(action)
            }
        }
        function onRefused() {
            root.looking = false
            root.tell(qsTr("The computer did not do it"), "")
        }
    }
}
