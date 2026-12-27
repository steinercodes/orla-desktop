import QtQml
import Orla.Services

Section {
    id: root

    // The saved network of the page that is open.
    readonly property var chosen: Network.networkList.find(network => network.id === thing && network.saved) ?? null
    readonly property var servers: [["", qsTr("From the network")], ["fast", qsTr("Fast (1.1.1.1)")], ["family", qsTr("Family (1.1.1.3)")]]
    // Only after the person asked to see it, and only here.
    property string shownPassword: ""

    readonly property Connections hotspot: Connections {
        target: Hotspot
        function onPassword(text) { root.shownPassword = text }
        function onChanged() {
            if (!Hotspot.on) {
                root.shownPassword = ""
            }
        }
    }

    function details(network) {
        return { kind: "action", value: qsTr("Details of %1").arg(network.name), symbol: "right", run: () => Guide.go(name, "", network.id) }
    }
    function line(network) {
        const near = network.level > 0
        const strength = NetworkNames.strength(network.level).toLowerCase()
        const foreign = network.access === "other" && !network.saved
        const note = network.step !== "" ? NetworkNames.step(network.step)
            : network.current ? qsTr("Connected, %1").arg(NetworkNames.band(network.band))
            : foreign ? qsTr("It needs another program")
            : network.saved ? (network.hidden && !near ? qsTr("Saved, hidden network") : qsTr("Saved, %1").arg(strength))
            : network.access === "open" ? qsTr("Open, %1").arg(strength) : qsTr("Protected, %1").arg(strength)
        const controls = network.step !== "" ? [{ kind: "busy" }, { kind: "button", value: qsTr("Cancel"), run: () => Network.leave() }]
            : network.current ? [{ kind: "used", value: qsTr("In use") }]
            : !foreign && (near || network.hidden) ? [{ kind: "button", value: qsTr("Connect"), run: () => Network.join(network.id) }] : []
        return Object.assign(row(network.name, note, ...controls, ...(network.saved ? [details(network)] : [])),
            { symbol: NetworkNames.signal(network.level) })
    }
    function about(network) {
        const channel = network.channel > 0 ? [fact(qsTr("Channel"), "", qsTr("%1, %2").arg(network.channel).arg(NetworkNames.band(network.band)))] : []
        const now = network.current && network.step === "" ? [
            fact(qsTr("Speed of the link"), "", qsTr("%1 Mb/s").arg(network.rate)),
            fact(qsTr("IP address"), "", network.address),
            fact(qsTr("Router"), "", network.gateway),
            fact(qsTr("Physical address"), "", network.hardwareAddress)
        ].filter(one => one.controls[0].value !== "") : []
        return [fact(qsTr("Security"), "", network.security !== "" ? network.security : qsTr("Open, without a password")), ...channel, ...now]
    }

    onOpened: Network.scan()

    name: "net"
    title: qsTr("Wi-Fi and network")
    note: qsTr("Networks nearby, cable and airplane mode")
    symbol: "wifi"
    thingTitle: chosen?.name ?? ""
    thingGroups: chosen === null ? [] : [
        {
            title: "",
            rows: [
                Object.assign(row(chosen.step !== "" ? qsTr("Connecting") : chosen.current ? qsTr("Connected") : qsTr("Saved"),
                    chosen.step !== "" ? NetworkNames.step(chosen.step) : chosen.level === 0 ? NetworkNames.strength(0)
                        : qsTr("%1, %2").arg(NetworkNames.strength(chosen.level)).arg(NetworkNames.band(chosen.band)),
                    ...(chosen.step !== "" ? [{ kind: "busy" }] : []),
                    ...(chosen.current ? [{ kind: "button", value: chosen.step !== "" ? qsTr("Cancel") : qsTr("Disconnect"), run: () => Network.leave() }]
                        : Network.enabled && (chosen.level > 0 || chosen.hidden)
                            ? [{ kind: "button", value: qsTr("Connect"), run: () => Network.join(chosen.id) }] : [])),
                    { symbol: NetworkNames.signal(chosen.level) }),
                toggle(qsTr("Join automatically"), qsTr("When the network is near"), chosen.automatic, on => Network.setAutomatic(chosen.id, on)),
                toggle(qsTr("Limited network"), qsTr("Tells the programs to download less on it"), chosen.limited, on => Network.setLimited(chosen.id, on)),
                toggle(qsTr("Private address"), chosen.addressWaits ? qsTr("It changes when you connect again")
                    : qsTr("Uses another physical address in each network"), chosen.privateAddress,
                    on => Network.setPrivateAddress(chosen.id, on)),
                list(qsTr("Name server (DNS)"), chosen.nameServer === "other" ? qsTr("Another program chose the one of now") : "",
                    servers, chosen.nameServer, server => Network.setNameServer(chosen.id, server), qsTr("Other"))
            ]
        },
        { title: qsTr("Information"), rows: about(chosen) },
        {
            title: "",
            rows: [
                row(qsTr("Forget this network"), qsTr("It will ask for the password next time"), { kind: "button", value: qsTr("Forget"), danger: true, run: () => {
                    Network.forget(chosen.id)
                    Guide.go(name)
                } })
            ]
        }
    ]
    groups: {
        const away = Network.available ? "" : qsTr("The network service is not answering")
        const top = []
        if (Network.hasWifi) {
            top.push(Object.assign(toggle(qsTr("Wi-Fi"), Network.current.id !== "" && Network.current.step === "" ? NetworkNames.joined(Network.current.name)
                : AirplaneMode.on ? qsTr("Turned off by the airplane mode")
                : Network.enabled && Network.current.id === "" ? qsTr("On, not connected") : NetworkNames.state,
                Network.enabled, on => Network.enabled = on),
                { symbol: Network.enabled ? "wifi" : "wifiOff", reason: Network.blocked ? qsTr("A key or a switch of this computer keeps it off") : "" }))
        } else {
            top.push(Object.assign(fact(qsTr("Wi-Fi"), away !== "" ? away : qsTr("This computer has no Wi-Fi card"), ""), { symbol: "wifiOff" }))
        }
        if (Network.hasCable) {
            top.push(Object.assign(fact(qsTr("Wired network"), NetworkNames.cable, Network.cableAddress), { symbol: "globe" }))
        }
        if (Network.hasWifi || Bluetooth.available) {
            top.push(Object.assign(toggle(qsTr("Airplane mode"), qsTr("Turns off Wi-Fi and Bluetooth at once"), AirplaneMode.on, on => AirplaneMode.on = on),
                { symbol: "power" }))
        }
        if (!Network.hasWifi || !Network.enabled) {
            return [{ title: "", rows: top }]
        }
        const mine = Network.networkList.filter(network => network.saved || network.current)
        const others = Network.networkList.filter(network => !network.saved && !network.current)
        return [
            { title: "", rows: top },
            { title: qsTr("Your networks"), rows: mine.map(line), isLong: true },
            {
                title: Network.scanning ? qsTr("Searching…") : qsTr("Nearby"), isLong: true,
                rows: [
                    ...others.map(line),
                    Object.assign(row(qsTr("Search again"), "", Network.scanning ? { kind: "busy" }
                        : { kind: "button", value: qsTr("Search"), run: () => Network.scan() }), { symbol: "refresh" }),
                    Object.assign(button(qsTr("Hidden network"), qsTr("Write the name of a network that is not in the list"), qsTr("Add"),
                        () => Guide.ask({ title: qsTr("Hidden network"), text: qsTr("Write the exact name of the network."), label: qsTr("Name of the network"),
                            confirmation: qsTr("Continue"), length: 32, run: text => Network.joinHidden(text) })), { symbol: "plus" })
                ]
            },
            { title: qsTr("Share"), rows: shared() }
        ].filter(group => group.rows.length > 0)
    }

    function shared() {
        if (!Hotspot.available) {
            return []
        }
        const point = toggle(qsTr("Access point"), Hotspot.starting ? qsTr("Starting…") : Hotspot.on ? qsTr("Network “%1” visible nearby").arg(Hotspot.name)
            : qsTr("Shares the connection of this computer with other devices"), Hotspot.on, on => Hotspot.on = on)
        const secret = row(qsTr("Password of the access point"), qsTr("For the devices that connect to it"),
            shownPassword !== "" ? { kind: "fact", value: shownPassword } : { kind: "button", value: qsTr("Show"), run: () => Hotspot.askPassword() })
        return [
            Object.assign(point, { symbol: "spot", reason: Hotspot.obstacle === "alone" ? qsTr("It needs another connection to share, such as a cable") : "" }),
            ...(Hotspot.on && !Hotspot.starting ? [Object.assign(secret, { symbol: "key" })] : [])
        ]
    }
}
