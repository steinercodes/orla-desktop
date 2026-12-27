import QtQuick
import Orla.Services

Section {
    id: root

    readonly property var displays: Displays.list
    readonly property bool several: displays.length > 1

    function sizeName(size) {
        return size.replace("x", " × ")
    }
    function rateName(rate) {
        return qsTr("%1 Hz").arg(Number(rate).toLocaleString(Qt.locale(), "f", Number.isInteger(rate) ? 0 : 2))
    }
    // Where a monitor can be, beside each of the others.
    function places(display) {
        const others = displays.filter(other => other.id !== display.id && other.on && !other.place.startsWith("same:"))
        return [].concat(...others.map(other => [["right:" + other.id, qsTr("To the right of %1").arg(other.name)],
            ["left:" + other.id, qsTr("To the left of %1").arg(other.name)], ["above:" + other.id, qsTr("Above %1").arg(other.name)],
            ["below:" + other.id, qsTr("Below %1").arg(other.name)], ["same:" + other.id, qsTr("The same picture as %1").arg(other.name)]]))
    }
    function rowsOf(display) {
        const change = what => value => Displays.change(display.id, what, value)
        const copy = display.place.startsWith("same:")
        const last = display.on && displays.filter(other => other.on).length === 1
        return [
            ...(several ? [Object.assign(toggle(qsTr("Use this screen"), "", display.on, change("on")),
                { reason: last ? qsTr("It is the only one that is on") : display.on && !display.turnsOff ? qsTr("This screen does not let the computer turn it off") : "" })] : []),
            ...(display.on ? [
                ...(several ? [
                    Object.assign(toggle(qsTr("Main screen"), qsTr("It has the dock and the panels"), display.primary, () => change("primary")(true)),
                        { reason: display.primary ? qsTr("To change it, choose another screen") : copy ? qsTr("It shows the picture of another screen") : "" }),
                    list(qsTr("Position"), "", places(display), display.place, change("place"))
                ] : []),
                display.sizes.length > 1 ? list(qsTr("Resolution"), "", display.sizes.map(size => [size, sizeName(size)]), display.size, change("size"))
                    : fact(qsTr("Resolution"), "", sizeName(display.size)),
                display.rates.length > 1 ? list(qsTr("Refresh rate"), qsTr("A higher one makes the motion smoother"),
                        display.rates.map(rate => [rate, rateName(rate)]), display.rate, change("rate"))
                    : fact(qsTr("Refresh rate"), "", rateName(display.rate)),
                list(qsTr("Size of everything"), qsTr("Texts, buttons and windows"), display.scales.map(scale => [scale, qsTr("%1%").arg(scale)]),
                    display.scale, change("scale")),
                list(qsTr("Rotation"), "", [[0, qsTr("None")], [90, qsTr("To the right")], [180, qsTr("Upside down")], [270, qsTr("To the left")]],
                    display.rotation, change("rotation"))
            ] : [])
        ]
    }

    name: "screen"
    title: qsTr("Screen")
    note: several ? qsTr("Brightness, night light and arrangement") : qsTr("Brightness, night light and size")
    symbol: "sun"
    groups: [
        {
            title: "",
            rows: Brightness.lights.length === 0
                ? [Object.assign(range(qsTr("Brightness"), "", 100, Brightness.least, 100, "%", () => {}),
                    { reason: qsTr("This screen does not let the computer change it") })]
                : Brightness.lights.map(light => range(Brightness.lights.length === 1 ? qsTr("Brightness") : qsTr("Brightness of %1").arg(light.name), "",
                    light.percent, Brightness.least, 100, "%", percent => Brightness.set(light.id, percent)))
        },
        {
            title: qsTr("Night light"),
            rows: [
                toggle(qsTr("Turn on now"), qsTr("Warmer tones, to rest the eyes"), NightLight.now, on => NightLight.now = on),
                toggle(qsTr("Turn on at a time"), NightLight.active && NightLight.scheduled && !NightLight.now ? qsTr("Active at this moment") : "",
                    NightLight.scheduled, on => NightLight.scheduled = on),
                ...(NightLight.scheduled ? [
                    row(qsTr("Starts at"), "", { kind: "text", value: NightLight.from, width: 130, length: 5, set: time => NightLight.from = time }),
                    row(qsTr("Ends at"), "", { kind: "text", value: NightLight.to, width: 130, length: 5, set: time => NightLight.to = time })
                ] : []),
                range(qsTr("Intensity"), "", NightLight.warmth, 10, 100, "%", warmth => NightLight.warmth = warmth)
            ]
        },
        ...displays.map(display => ({ title: several ? display.name : qsTr("Picture"), rows: rowsOf(display) }))
    ]
}
