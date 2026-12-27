import QtQml

// All of the settings, in the order of design/Ajustes.dc.html, and the search in them.
QtObject {
    id: root

    readonly property var groups: [
        { title: "", sections: [home] },
        { title: qsTr("Customize"), sections: [style, look, wall, bar, dock] },
        { title: qsTr("Work"), sections: [desks, windows, keys, apps] },
        { title: qsTr("Device"), sections: [screen, sound, net, bt, power, store] },
        { title: qsTr("System"), sections: [notif, user, lock, time, priv, access, backup, about] }
    ]
    readonly property var all: [].concat(...groups.map(group => group.sections))

    property Section home: HomeSection {}
    property Section style: StylesSection {}
    property Section look: LookSection {}
    property Section wall: WallpaperSection {}
    property Section bar: BarSection {}
    property Section dock: DockSection {}
    property Section desks: DesktopsSection {}
    property Section windows: WindowsSection {}
    property Section keys: ShortcutsSection {}
    property Section apps: ApplicationsSection {}
    property Section screen: ScreenSection {}
    property Section sound: SoundSection {}
    property Section net: NetworkSection {}
    property Section bt: BluetoothSection {}
    property Section power: PowerSection {}
    property Section store: StorageSection {}
    property Section notif: NoticesSection {}
    property Section user: AccountsSection {}
    property Section lock: LockSection {}
    property Section time: TimeSection {}
    property Section priv: PrivacySection {}
    property Section access: AccessSection {}
    property Section backup: BackupSection {}
    property Section about: AboutSection {}

    function named(name) {
        return all.find(section => section.name === name) ?? null
    }
    // Without accents or capital letters.
    function fold(text) {
        return text.normalize("NFD").replace(/[\u0300-\u036f]/g, "").toLowerCase().trim()
    }
    // The sections first, and then their rows. A section that matches brings all of its rows, except for long lists.
    function search(text) {
        const wanted = fold(text)
        if (wanted === "") {
            return []
        }
        const sections = [], rows = []
        for (const section of all) {
            const named = fold(section.title).includes(wanted)
            if (named) {
                sections.push({ title: section.title, where: qsTr("Section"), symbol: section.symbol, section: section.name, row: "" })
            }
            for (const group of section.groups) {
                for (const row of group.rows) {
                    const options = [].concat(...row.controls.map(control => control.options ?? [])).map(option => option[1])
                    if ((named && !group.isLong) || fold([row.title, row.note, ...options].join(" ")).includes(wanted)) {
                        rows.push({ title: row.title, where: section.title + (group.title !== "" ? ", " + group.title : ""),
                            symbol: section.symbol, section: section.name, row: row.title })
                    }
                }
            }
        }
        return [...sections, ...rows].slice(0, 24)
    }
}
