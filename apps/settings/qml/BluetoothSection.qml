import Orla.Services

Section {
    id: root

    // The saved device of the page that is open.
    readonly property var chosen: Bluetooth.deviceList.find(device => device.id === thing && device.saved) ?? null
    readonly property var output: chosen === null ? null : BluetoothNames.soundOf(Sound.outputList, chosen.address)
    readonly property var input: chosen === null ? null : BluetoothNames.soundOf(Sound.inputList, chosen.address)

    function line(device) {
        const note = device.step !== "" ? BluetoothNames.step(device.step)
            : device.connected ? (device.battery >= 0 ? qsTr("Connected, %1% of battery").arg(device.battery) : qsTr("Connected"))
            : device.saved ? qsTr("Disconnected") : BluetoothNames.what(device.kind)
        const act = device.step !== "" ? { kind: "busy" }
            : device.connected ? { kind: "button", value: qsTr("Disconnect"), run: () => Bluetooth.disconnectFrom(device.id) }
            : { kind: "button", value: device.saved ? qsTr("Connect") : qsTr("Pair"), run: () => Bluetooth.connectTo(device.id) }
        const details = { kind: "action", value: qsTr("Details of %1").arg(device.name), symbol: "right", run: () => Guide.go(name, "", device.id) }
        return Object.assign(row(device.name, note, act, ...(device.saved ? [details] : [])), { symbol: BluetoothNames.symbol(device.kind) })
    }
    // Another one, when the person does not want the one of the device.
    function otherThan(list, used) {
        return list.find(one => one.id !== used.id)?.id ?? used.id
    }

    name: "bt"
    title: qsTr("Bluetooth")
    note: qsTr("Headphones, speakers, mice and keyboards without a cable")
    symbol: "bt"
    thingTitle: chosen?.name ?? ""
    thingGroups: chosen === null ? [] : [
        {
            title: "",
            rows: [
                Object.assign(row(chosen.step !== "" ? BluetoothNames.step(chosen.step) : chosen.connected ? qsTr("Connected") : qsTr("Disconnected"),
                    BluetoothNames.what(chosen.kind), ...(chosen.step !== "" ? [{ kind: "busy" }] : !Bluetooth.enabled ? []
                        : chosen.connected ? [{ kind: "button", value: qsTr("Disconnect"), run: () => Bluetooth.disconnectFrom(chosen.id) }]
                        : [{ kind: "button", value: qsTr("Connect"), run: () => Bluetooth.connectTo(chosen.id) }])),
                    { symbol: BluetoothNames.symbol(chosen.kind) }),
                button(qsTr("Name"), chosen.name, qsTr("Rename"), () => Guide.ask({ title: qsTr("Rename the device"), label: qsTr("Name"), value: chosen.name,
                    confirmation: qsTr("Save"), length: 24, run: text => Bluetooth.rename(root.thing, text) })),
                ...(output !== null ? [toggle(qsTr("Use for the sound"), qsTr("Music, videos and notices come out here"), output.inUse,
                    on => Sound.useOutput(on ? output.id : otherThan(Sound.outputList, output)))] : []),
                ...(input !== null ? [toggle(qsTr("Use its microphone"), "", input.inUse,
                    on => Sound.useInput(on ? input.id : otherThan(Sound.inputList, input)))] : [])
            ]
        },
        ...(chosen.battery >= 0 ? [{ title: qsTr("Battery"), rows: [fact(qsTr("Charge"), BluetoothNames.battery(chosen.battery), qsTr("%1%").arg(chosen.battery))] }] : []),
        {
            title: "",
            rows: [
                row(qsTr("Forget this device"), qsTr("It will have to be paired again"), { kind: "button", value: qsTr("Forget"), danger: true, run: () => {
                    Bluetooth.forget(chosen.id)
                    Guide.go(name)
                } })
            ]
        }
    ]
    groups: {
        if (!Bluetooth.available) {
            return [{ title: "", rows: [Object.assign(fact(qsTr("Bluetooth"), qsTr("This computer has no Bluetooth, or its service is not answering"), ""), { symbol: "bt" })] }]
        }
        const whole = Object.assign(toggle(qsTr("Bluetooth"), AirplaneMode.on ? qsTr("Turned off by the airplane mode")
            : !Bluetooth.enabled ? qsTr("Off") : Bluetooth.connectedCount === 0 ? qsTr("No device connected") : qsTr("%n device(s) connected", "", Bluetooth.connectedCount),
            Bluetooth.enabled, on => Bluetooth.enabled = on), { symbol: "bt" })
        if (!Bluetooth.enabled) {
            return [{ title: "", rows: [whole] }]
        }
        const mine = Bluetooth.deviceList.filter(device => device.saved)
        const others = Bluetooth.deviceList.filter(device => !device.saved)
        return [
            {
                title: "",
                rows: [whole, toggle(qsTr("Stay visible"), qsTr("Other devices find “%1”").arg(Bluetooth.name), Bluetooth.visible, on => Bluetooth.visible = on)]
            },
            { title: qsTr("Your devices"), rows: mine.map(line), isLong: true },
            {
                title: Bluetooth.searching ? qsTr("Searching…") : qsTr("Add"), isLong: true,
                rows: [
                    ...others.map(line),
                    Object.assign(row(Bluetooth.searching ? qsTr("Searching for devices nearby") : qsTr("Search for devices"), qsTr("Put the device in pairing mode"),
                        ...(Bluetooth.searching ? [{ kind: "busy" }, { kind: "button", value: qsTr("Stop"), run: () => Bluetooth.stopSearch() }]
                            : [{ kind: "button", value: qsTr("Search"), primary: true, run: () => Bluetooth.search() }])), { symbol: "search" })
                ]
            }
        ].filter(group => group.rows.length > 0)
    }
}
