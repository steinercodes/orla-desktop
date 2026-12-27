import Orla.Services

Section {
    id: root

    // O.AUD.EQ of design/orla-aparelhos.js.
    readonly property var presets: [
        [qsTr("Flat"), [0, 0, 0, 0, 0]], [qsTr("More bass"), [7, 4, 0, 0, 1]], [qsTr("Voice"), [-4, -1, 4, 4, 0]],
        [qsTr("Bright"), [0, -1, 0, 4, 6]], [qsTr("Night"), [-6, -2, 2, 1, -3]]
    ]
    readonly property string away: Sound.available ? "" : qsTr("The sound service is not answering")
    readonly property string silence: away || (Sound.output.id === "" ? qsTr("No sound output") : SoundNames.silence)

    readonly property string key: GlobalKeys.keys("mic", GlobalKeys.revision).join(" ")

    // Each device with its button, or with a mark when it is the one in use. One without a cable has a page of its own.
    function devices(list, symbolOf, use) {
        return list.map(device => {
            const wireless = Bluetooth.deviceList.find(one => BluetoothNames.soundOf([device], one.address) !== null)
            const controls = [device.inUse ? { kind: "used", value: qsTr("In use") } : { kind: "button", value: qsTr("Use"), run: () => use(device.id) }]
            if (wireless) {
                controls.push({ kind: "action", value: qsTr("Details of %1").arg(device.name), symbol: "right", run: () => Guide.go("bt", "", wireless.id) })
            }
            return Object.assign(row(device.name, SoundNames.place(device.kind), ...controls), { symbol: symbolOf(device.kind) })
        })
    }
    // A range that is heard when the person lets go of it.
    function heard(description, effect) {
        description.controls[0].done = () => Sound.play(effect)
        return description
    }

    name: "sound"
    title: qsTr("Sound")
    note: qsTr("Output, input, volumes and equalizer")
    symbol: "vol"
    head: SoundHead {}
    groups: [
        {
            title: qsTr("Output"),
            rows: [
                ...(Sound.outputList.length === 0 ? [fact(qsTr("No sound output"), away || qsTr("Connect speakers or headphones"), "")] : []),
                ...devices(Sound.outputList, SoundNames.output, id => {
                    Sound.useOutput(id)
                    Sound.play("volume")
                }),
                Object.assign(toggle(qsTr("Volume above 100%"), qsTr("Up to 150%. The sound may distort"), Sound.amplified, on => Sound.amplified = on),
                    { reason: away }),
                Object.assign(heard(range(qsTr("Balance"), Sound.mono ? qsTr("Without effect while the sound is mono")
                    : Sound.balance === 0 ? qsTr("In the middle") : Sound.balance < 0 ? qsTr("More to the left") : qsTr("More to the right"),
                    Sound.balance, -100, 100, "", balance => Sound.balance = balance, 5), "notice"),
                    { reason: away || (Sound.output.hasBalance ? "" : qsTr("This output does not have two sides")) }),
                toggle(qsTr("Mono sound"), qsTr("Both sides play the same"), Sound.mono, on => Sound.mono = on)
            ]
        },
        {
            title: qsTr("Volume of each application"),
            rows: [
                ...Sound.programList.map(program => Object.assign(
                    range(program.name, "", program.muted ? 0 : program.volume, 0, 100, "%", percent => Sound.setProgramVolume(program.id, percent)),
                    { icon: program.icon, ownIcon: program.ownIcon })),
                Object.assign(heard(range(qsTr("Notices and system"), qsTr("The sounds of Orla"), Sound.effectsVolume, 0, 100, "%",
                    percent => Sound.effectsVolume = percent), "notice"), { icon: "notices", ownIcon: true })
            ]
        },
        {
            title: qsTr("Equalizer"),
            rows: [
                row(qsTr("Preset"), qsTr("For everything that this computer plays"), {
                    kind: "list",
                    options: root.presets.map(([name, gains]) => [gains.join(), name]),
                    value: Sound.equalizer.join(),
                    otherwise: qsTr("My own"),
                    set: gains => Sound.equalizer = gains.split(",").map(Number)
                }),
                Object.assign(row(qsTr("Bands"), "", { kind: "bands", value: Sound.equalizer, set: gains => Sound.equalizer = gains }), { wide: true })
            ]
        },
        {
            title: qsTr("Input"),
            rows: Sound.inputList.length === 0 ? [fact(qsTr("No microphone"), away || qsTr("Connect one to speak"), "")] : [
                ...devices(Sound.inputList, SoundNames.input, id => Sound.useInput(id)),
                range(qsTr("Volume of the microphone"), "", Sound.inputVolume, 0, 100, "%", percent => Sound.inputVolume = percent),
                toggle(qsTr("Turn the microphone off"), root.key === "" ? "" : qsTr("Shortcut %1").arg(root.key),
                    Sound.inputMuted, on => Sound.inputMuted = on)
            ]
        },
        {
            title: qsTr("Sounds of the system"),
            rows: [
                toggle(qsTr("Play sounds"), root.silence || qsTr("Short ones, that tell what happens"), Sound.effects, on => Sound.effects = on),
                list(qsTr("Timbre"), "", [["water", qsTr("Water")], ["wood", qsTr("Wood")], ["crystal", qsTr("Crystal")]], Sound.timbre,
                    timbre => {
                        Sound.timbre = timbre
                        Sound.listen(["notice"])
                    }),
                ...SoundNames.moments.map(moment => row(moment.title, "",
                    { kind: "action", value: qsTr("Listen: %1").arg(moment.title), symbol: "play", disabled: root.silence !== "",
                        run: () => Sound.listen(moment.effects) },
                    { kind: "switch", value: !Sound.silenced.includes(moment.effects[0]), disabled: !Sound.effects,
                        set: on => Sound.setSilenced(moment.effects, !on) }))
            ]
        }
    ]
}
