import Orla
import Orla.Settings

Section {
    name: "look"
    title: qsTr("Appearance")
    note: qsTr("Theme, colors, letters and glass")
    symbol: "palette"
    head: ThemeCards {}
    groups: [
        {
            title: "",
            rows: [
                row(qsTr("Accent color"), Appearance.accent === "custom" ? qsTr("Custom") : Theme.selectedAccent.name, { kind: "colors" })
            ]
        },
        {
            title: qsTr("Text"),
            rows: [
                list(qsTr("Letters"), qsTr("Used in the whole system"),
                    [["onest", "Onest"], ["system", qsTr("Of the system")], ["serif", qsTr("With serifs")], ["mono", qsTr("Fixed width")]],
                    Appearance.font, font => Appearance.font = font),
                range(qsTr("Text size"), qsTr("For every application of Orla"), Appearance.textScale, 85, 135, "%", size => Appearance.textScale = size, 5)
            ]
        },
        {
            title: qsTr("Glass and motion"),
            rows: [
                range(qsTr("Transparency"),
                    Theme.highContrast ? qsTr("Turned off by the high contrast") : qsTr("How much of what is behind shows through the windows"),
                    Appearance.glass, 0, 100, "%", glass => Appearance.glass = glass),
                toggle(qsTr("Animations"), qsTr("Transitions of windows, menus and panels"), Appearance.motion, on => Appearance.motion = on)
            ]
        },
        {
            title: qsTr("On the desktop"),
            rows: [
                toggle(qsTr("Show icons"), qsTr("Files and shortcuts over the wallpaper"), Desktop.arrangement.desktopIcons,
                    on => Desktop.arrangement.desktopIcons = on),
                choice(qsTr("Size of the icons"), "", [["s", qsTr("Small")], ["m", qsTr("Medium")], ["l", qsTr("Large")]],
                    Desktop.iconSize, size => Desktop.iconSize = size),
                toggle(qsTr("Align to the grid"), qsTr("The icons go into columns"), Desktop.iconsAligned, on => Desktop.iconsAligned = on),
                toggle(qsTr("Clock widget"), "", Desktop.clock, on => Desktop.clock = on),
                toggle(qsTr("Agenda widget"), qsTr("The next events and holidays"), Desktop.agenda, on => Desktop.agenda = on),
                toggle(qsTr("Media widget"), qsTr("Appears while there is something to play"), Desktop.media, on => Desktop.media = on),
                toggle(qsTr("Performance widget"), qsTr("Processor, memory, graphics card and temperatures"), Desktop.performance,
                    on => Desktop.performance = on)
            ]
        }
    ]
}
