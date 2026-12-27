import QtQml
import Orla.Services

Section {
    id: root

    // The groups and the names of O.ACTS in design/orla-janelas.js, for the actions that already exist.
    readonly property var actions: [
        [qsTr("System"), [["launch", qsTr("Applications menu")], ["overview", qsTr("Overview")], ["settings", qsTr("Settings")],
            ["cal", qsTr("Calendar and notices")], ["files", qsTr("Open the files")], ["terminal", qsTr("Open the terminal")], ["lock", qsTr("Lock")]]],
        [qsTr("Desktops"), [["deskNext", qsTr("Next desktop")], ["deskPrev", qsTr("Previous desktop")],
            ["sendNext", qsTr("Take the window to the next desktop")], ["sendPrev", qsTr("Take the window to the previous desktop")],
            ["deskNew", qsTr("New desktop")]]],
        [qsTr("Windows"), [["cycle", qsTr("Switch between windows")], ["close", qsTr("Close window")], ["min", qsTr("Minimize")], ["up", qsTr("Maximize")],
            ["down", qsTr("Restore or minimize")], ["snapL", qsTr("Place on the left")], ["snapR", qsTr("Place on the right")],
            ["tile", qsTr("Arrange in a grid")], ["showDesk", qsTr("Show the desktop")]]],
        [qsTr("Sound and light"), [["volUp", qsTr("Raise the volume")], ["volDown", qsTr("Lower the volume")], ["mute", qsTr("Mute")],
            ["mic", qsTr("Turn the microphone on or off")], ["lightUp", qsTr("Raise the brightness")],
            ["lightDown", qsTr("Lower the brightness")]]]
    ]
    // Each reading asks the compositor for all of the keys.
    readonly property list<string> changed: GlobalKeys.customized
    readonly property string away: GlobalKeys.available ? "" : qsTr("The compositor is not answering")
    property Binding names: Binding {
        target: GlobalKeys
        property: "names"
        value: root.actions.reduce((names, group) => Object.assign(names, ...group[1].map(([id, name]) => ({ [id]: name }))), {})
    }

    name: "keys"
    title: qsTr("Shortcuts")
    note: qsTr("Click on a shortcut and press the new keys")
    symbol: "keyboard"
    groups: [
        ...actions.map(([title, list]) => ({
            title: title,
            rows: list.map(([id, name]) => Object.assign(
                row(name, changed.includes(id) ? qsTr("Changed by you") : "", { kind: "keys", value: id }),
                { reason: away || (id === "lock" && !ScreenLock.available ? qsTr("This session has no lock screen") : "") }))
        })),
        {
            title: "",
            rows: [
                fact(qsTr("Go straight to a desktop"), "", qsTr("Meta 1 to 9")),
                fact(qsTr("Take the window along"), "", qsTr("Meta Shift 1 to 9")),
                Object.assign(button(qsTr("Go back to the original shortcuts"), "", qsTr("Restore"), () => {
                    if (GlobalKeys.restore()) {
                        Guide.say(qsTr("Shortcuts restored"))
                    }
                }), { reason: away })
            ]
        }
    ]
}
