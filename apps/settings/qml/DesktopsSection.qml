import Orla.Settings

Section {
    readonly property string away: Desks.available ? "" : qsTr("The shell of Orla is not answering")

    // The one of a desktop, by itself or as all of the others.
    function wallpaper(desktop) {
        return Desktop.desktopWallpapers[desktop] ?? Desktop.wallpaper
    }
    // The five of the design, and the picture of the person when the desktop has one.
    function wallpapers(desktop) {
        const used = wallpaper(desktop)
        return [...Wallpapers.ids.map(id => [id, Wallpapers.names[id]]), ...(Wallpapers.ids.includes(used) ? [] : [[used, qsTr("Own picture")]])]
    }
    function count(windows) {
        return windows === 0 ? qsTr("Empty") : windows === 1 ? qsTr("1 window") : qsTr("%1 windows").arg(windows)
    }

    name: "desks"
    title: qsTr("Desktops")
    note: qsTr("Keep the windows of each subject apart")
    symbol: "windows"
    groups: [
        {
            title: "",
            rows: [
                ...Desks.list.map((desktop, index) => Object.assign(
                    row(desktop.current ? qsTr("Current desktop") : qsTr("Desktop %1").arg(index + 1), count(desktop.windows),
                        { kind: "text", value: desktop.name, width: 150, set: name => Desks.rename(desktop.id, name) },
                        ...(Desktop.wallpaperPerDesktop ? [{ kind: "list", options: wallpapers(desktop.id),
                            value: wallpaper(desktop.id), set: id => Desktop.setDesktopWallpaper(desktop.id, id) }] : []),
                        { kind: "action", value: qsTr("Move up"), symbol: "up", disabled: index === 0, run: () => Desks.move(desktop.id, -1) },
                        { kind: "action", value: qsTr("Move down"), symbol: "down", disabled: index === Desks.list.length - 1, run: () => Desks.move(desktop.id, 1) },
                        { kind: "action", value: qsTr("Remove %1").arg(desktop.name), symbol: "trash", disabled: Desks.list.length < 2,
                            run: () => Desks.remove(desktop.id) }),
                    { symbol: "desktop", reason: away })),
                Object.assign(row(qsTr("New desktop"), qsTr("Or drag a window to “New desktop” in the overview"),
                    { kind: "button", value: qsTr("Create"), primary: true, run: () => Desks.add() }), { symbol: "plus", reason: away })
            ]
        },
        {
            title: qsTr("Behavior"),
            rows: [
                toggle(qsTr("A wallpaper for each desktop"), "", Desktop.wallpaperPerDesktop, on => Desktop.wallpaperPerDesktop = on),
                toggle(qsTr("Desktops in the bar"), "", Desktop.barDesktops, on => Desktop.barDesktops = on),
                Object.assign(button(qsTr("See all of them at once"), qsTr("Drag windows from one desktop to another"), qsTr("Overview"),
                    () => Desks.showOverview()), { reason: away })
            ]
        }
    ]
}
