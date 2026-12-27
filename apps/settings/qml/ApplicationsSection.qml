Section {
    readonly property string away: Programs.inOrla ? "" : qsTr("Only inside of an Orla session")

    function program(kind, options, value, set, missing) {
        return Object.assign(row(kind, options.length > 0 ? "" : missing,
            ...(options.length > 0 ? [{ kind: "list", options: options.map(one => [one.application, one.name]), value: value, set: set }] : [])))
    }

    name: "apps"
    title: qsTr("Applications")
    note: qsTr("What opens with the system, and what opens the links")
    symbol: "open"
    groups: [
        {
            title: qsTr("Default applications"),
            rows: [
                Object.assign(program(qsTr("Browser"), Programs.browsers, Programs.browser, id => Programs.browser = id, qsTr("No browser is installed")),
                    { reason: away }),
                program(qsTr("Terminal"), Programs.terminals, Programs.terminal, id => Programs.terminal = id, qsTr("No terminal is installed"))
            ]
        },
        {
            title: qsTr("Open at the start"),
            isLong: true,
            rows: Programs.list.map(program => Object.assign(
                row(program.name, program.description,
                    { kind: "switch", value: Programs.atStart.includes(program.application), set: on => Programs.setAtStart(program.application, on) },
                    { kind: "action", value: qsTr("Open %1").arg(program.name), symbol: "open", run: from => Programs.open(program.application, from) }),
                { icon: program.icon, ownIcon: program.ownIcon }))
        }
    ]
}
