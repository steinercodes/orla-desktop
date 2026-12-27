import Orla.Services
import Orla.Settings

Section {
    id: root

    // Nothing here acts on the computer when the session cannot do it.
    readonly property string away: PowerActions.canSuspend ? "" : qsTr("This computer does not offer it here")

    name: "power"
    title: qsTr("Energy")
    note: Battery.present ? qsTr("Battery and consumption") : qsTr("Consumption and rest")
    symbol: "power"
    groups: [
        ...(Battery.present ? [{
            title: qsTr("Battery"),
            rows: [
                // Not every computer knows how long it takes.
                row(qsTr("%1%").arg(Battery.percent), PowerNames.state, ...(PowerNames.time ? [{ kind: "fact", value: PowerNames.time }] : [])),
                toggle(qsTr("Show the percentage in the bar"), "", PowerPreferences.showPercent, on => PowerPreferences.showPercent = on)
            ]
        }] : []),
        {
            title: qsTr("Consumption"),
            rows: [
                choice(qsTr("Mode"), PowerMode.mode === "saver" ? qsTr("Without glass and without animations") : PowerMode.mode === "performance"
                    ? qsTr("More speed, more energy") : qsTr("All of the effects on"),
                    PowerMode.modes.map(mode => [mode, PowerNames.mode(mode)]), PowerMode.mode, mode => PowerMode.mode = mode)
            ]
        },
        {
            title: qsTr("Rest"),
            rows: [
                list(qsTr("Turn off the screen"), qsTr("When nobody uses the computer. A video keeps it on"),
                    [[0, qsTr("Never")], ...[1, 2, 5, 10, 15, 30, 60].map(minutes => [minutes, qsTr("After %n minute(s)", "", minutes)])],
                    PowerPreferences.screenOff, minutes => PowerPreferences.screenOff = minutes,
                    qsTr("After %n minute(s)", "", PowerPreferences.screenOff)),
                Object.assign(button(qsTr("Suspend now"), qsTr("Your windows stay open"), qsTr("Suspend"), () => PowerActions.run(PowerActions.Suspend)),
                    { reason: away }),
                link(qsTr("Automatic lock"), LockPreferences.minutes > 0
                    ? qsTr("After %n minute(s) without use", "", LockPreferences.minutes) : qsTr("Off"), "lock", "lock")
            ]
        }
    ]
}
