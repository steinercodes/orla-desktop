import QtQuick
import Orla.Files
import Orla.Services
import Orla.Settings
import Orla.Shell
import "rules.mjs" as Rules

// What each menu of the shell has. As in bar(), appMenu() and the others of design/Main.dc.html.
QtObject {
    id: root

    required property FileWorks works
    readonly property var line: ({ separator: true })

    signal renameRequested(desktop: string)
    signal messageRequested(text: string)
    signal welcomeRequested()

    // A section of the settings.
    function settings(section, label, symbol, from) {
        return { label: label, symbol: symbol, run: () => Shell.openSettings(section, from) }
    }
    function styles(from) {
        return settings("style", qsTr("Desktop style…"), "palette", from)
    }
    function wallpaper(from) {
        return settings("wall", qsTr("Wallpaper…"), "wall", from)
    }
    function newDesktop() {
        return { label: qsTr("New desktop"), symbol: "plus", keys: Shortcuts.text("deskNew"), run: () => Shell.addDesktop() }
    }

    function ofBar(kind, from) {
        switch (kind) {
        case "system":
            return ofSystem(from)
        case "application":
            return ofActive(from)
        case "go":
            return ofPlaces(from)
        case "session":
            return ofSession()
        default:
            return ofWindows()
        }
    }
    function ofSystem(from) {
        return [
            settings("about", qsTr("About Orla"), "info", from),
            Object.assign(settings("", qsTr("Settings…"), "sliders", from), { keys: Shortcuts.text("settings") }),
            line,
            { label: qsTr("Applications menu"), symbol: "grid", keys: Shortcuts.text("launch"), run: () => Commands.ToggleLauncher() },
            { label: qsTr("Overview"), symbol: "windows", keys: Shortcuts.text("overview"), run: () => Overview.show() },
            line,
            ...(Shell.safe ? [{ label: qsTr("Reopen in the normal mode"), symbol: "refresh", run: () => Shell.reopen() }] : []),
            { label: qsTr("Help"), symbol: "help", items: ofHelp(from) }
        ]
    }
    // In the prototype these are the end of the menu above, and the help is a menu of the bar. The owner of the design asked
    // for a button for these, and for the help inside of the other one.
    function ofSession() {
        return [
            ...(ScreenLock.available ? [{ label: qsTr("Lock"), symbol: "lock", keys: Shortcuts.text("lock"), run: () => ScreenLock.lock() }] : []),
            ...(LoginScreen.available ? [{ label: qsTr("Switch accounts…"), symbol: "users", run: () => LoginScreen.open() }] : []),
            { label: qsTr("Leave the account of %1").arg(OwnAccount.name), symbol: "logout", run: () => Shell.leave() },
            ...(PowerActions.canSuspend ? [{ label: qsTr("Suspend"), symbol: "moon", run: () => Departure.begin(PowerActions.Suspend) }] : []),
            ...(PowerActions.canRestart ? [{ label: qsTr("Restart…"), symbol: "restart", run: () => Departure.begin(PowerActions.Restart) }] : []),
            ...(PowerActions.canTurnOff ? [{ label: qsTr("Turn off…"), symbol: "power", run: () => Departure.begin(PowerActions.TurnOff) }] : [])
        ]
    }
    function ofActive(from) {
        const entry = Shell.activeApplication
        const active = Shell.activeWindow
        if (active.id === "") {
            return [...news(), line, wallpaper(from)]
        }
        return [
            ...(entry.application !== "" && !entry.oneWindow ? [{ label: qsTr("New window"), symbol: "plus", run: () => Shell.open(entry, from) }] : []),
            ...(entry.pin !== "" ? [pin(entry)] : []),
            ...(entry.application !== "" ? [notices(entry), line] : []),
            { label: qsTr("Close window"), symbol: "x", keys: Shortcuts.text("close"), disabled: !active.canClose, run: () => Shell.close([active.id]) },
            { label: qsTr("Quit %1").arg(entry.name), symbol: "power", run: () => Shell.close(entry.windows) }
        ]
    }
    // What a person makes on the desktop.
    function news() {
        return [
            { label: qsTr("New folder"), symbol: "newFolder", disabled: !works.hasFolder, run: () => works.make(true) },
            { label: qsTr("New text document"), symbol: "doc", disabled: !works.hasFolder, run: () => works.make(false) }
        ]
    }
    function notices(entry) {
        const muted = NoticePreferences.isMuted(entry.application)
        return { label: qsTr("Notices of this application"), checked: !muted, run: () => NoticePreferences.setMuted(entry.application, !muted) }
    }
    function ofPlaces(from) {
        return Places.all.map(place => ({ label: place.name, symbol: place.symbol, run: () => works.openPlace(place.url, from) }))
    }
    function ofHelp(from) {
        const guide = Shell.helpFile("guide.html")
        return [
            { label: qsTr("Introduction to Orla"), symbol: "fWave", run: () => welcomeRequested() },
            settings("keys", qsTr("Keyboard shortcuts"), "keyboard", from),
            { label: qsTr("Guide of Orla"), symbol: "globe", disabled: guide.toString() === "", run: () => Shell.openAddress(guide.toString(), from) }
        ]
    }
    function ofWindows() {
        const active = Shell.activeWindow
        const open = Shell.windows
        return [
            ...(active.id !== "" ? [...sizes(active), line] : []),
            arrangement("grid", qsTr("Arrange in a grid"), "grid", 1, Shortcuts.text("tile")),
            arrangement("columns", qsTr("Side by side"), "halfL", 2, ""),
            arrangement("cascade", qsTr("Cascade"), "windows", 1, ""),
            line,
            newDesktop(),
            { label: qsTr("Show the desktop"), symbol: "desktop", keys: Shortcuts.text("showDesk"), disabled: open.length === 0,
                run: () => Shell.showDesktop() },
            { label: qsTr("Close all"), symbol: "x", disabled: open.length === 0, run: () => Shell.close(open.map(window => window.id)) },
            ...(open.length > 0 ? [line] : []),
            ...open.map(window => ({ label: window.title, symbol: "", checked: window.active, run: () => Shell.activate(window.id) }))
        ]
    }
    // Of all windows of this desktop, which the script of the compositor does.
    function arrangement(kind, label, symbol, least, keys) {
        return { label: label, symbol: symbol, keys: keys, disabled: !WindowPlaces.available || Shell.windows.length < least,
            run: () => WindowPlaces.arrange(kind) }
    }
    function sizes(window) {
        const stays = !WindowPlaces.available || !window.canMaximize
        return [
            { label: qsTr("Minimize"), symbol: "minus", keys: Shortcuts.text("min"), disabled: !window.canMinimize,
                run: () => Shell.setMinimized(window.id, true) },
            { label: window.maximized ? qsTr("Restore") : qsTr("Maximize"), symbol: window.maximized ? "restore" : "max",
                keys: Shortcuts.text(window.maximized ? "down" : "up"), disabled: !window.canMaximize,
                run: () => Shell.setMaximized(window.id, !window.maximized) },
            { label: qsTr("Place on the left"), symbol: "halfL", keys: Shortcuts.text("snapL"), disabled: stays,
                run: () => WindowPlaces.take(window.id, Rules.left) },
            { label: qsTr("Place on the right"), symbol: "halfR", keys: Shortcuts.text("snapR"), disabled: stays,
                run: () => WindowPlaces.take(window.id, Rules.right) }
        ]
    }
    function ofWindow(window) {
        const everywhere = window.desktops.length === 0
        return [
            ...sizes(window),
            line,
            { label: qsTr("Always visible"), symbol: "pin", checked: window.keptAbove, run: () => Shell.setKeptAbove(window.id, !window.keptAbove) },
            { label: qsTr("Show on all desktops"), symbol: "windows", checked: everywhere,
                run: () => Shell.moveTo(window.id, everywhere ? Shell.currentDesktop : "") },
            ...Shell.otherDesktops(window).map(desktop => ({ label: qsTr("Move to %1").arg(desktop.name), symbol: "right",
                run: () => Shell.moveTo(window.id, desktop.id) })),
            line,
            { label: qsTr("Close"), symbol: "x", keys: Shortcuts.text("close"), disabled: !window.canClose, run: () => Shell.close([window.id]) }
        ]
    }
    function pin(entry) {
        return { label: entry.pinned ? qsTr("Unpin from the dock") : qsTr("Pin to the dock"), symbol: "pin",
            run: () => choose(Desktop.setPinned, entry, !entry.pinned) }
    }
    // It may be there under both of its names: pinned by itself, and the default one since then.
    function choose(set, entry, chosen) {
        set(entry.pin, chosen)
        if (!chosen && entry.application !== "") {
            set(entry.application, false)
        }
    }
    // Of an application, in the dock or in the menu of applications.
    function ofEntry(entry, from, opened) {
        const windows = entry.windows.map(id => Shell.window(id))
        return [
            ...windows.map(window => ({ label: window.title, symbol: "windows", checked: window.active, run: () => Shell.activate(window.id) })),
            ...(windows.length > 0 ? [line] : []),
            { label: windows.length > 0 && !entry.oneWindow ? qsTr("New window") : qsTr("Open"), symbol: "open",
                disabled: (windows.length > 0 && entry.oneWindow) || (entry.available && entry.application === ""),
                run: () => {
                    Shell.open(entry, from)
                    opened?.()
                } },
            ...(entry.pin !== "" ? [
                pin(entry),
                { label: entry.favorite ? qsTr("Remove from the favorites") : qsTr("Add to the favorites"), symbol: "star",
                    run: () => choose(Desktop.setFavorite, entry, !entry.favorite) }
            ] : []),
            ...(entry.application !== "" ? [{ label: qsTr("Create a shortcut on the desktop"), symbol: "desktop", disabled: !works.hasFolder, run: () => works.makeShortcut(entry) }] : []),
            ...(windows.length > 0 ? [line, { label: windows.length > 1 ? qsTr("Close %n window(s)", "", windows.length) : qsTr("Close"),
                symbol: "x", run: () => Shell.close(entry.windows) }] : [])
        ]
    }
    // deskMenuOf() of design/Main.dc.html.
    function ofDesktop(desktop) {
        const place = Shell.desktopStates.findIndex(other => other.id === desktop.id)
        const own = Desktop.wallpaperPerDesktop ? Wallpapers.ofDesktop(desktop.id) : ""
        return [
            { label: qsTr("Go to %1").arg(desktop.name), symbol: "desktop", run: () => Shell.activateDesktop(desktop.id) },
            { label: qsTr("Rename"), symbol: "edit", run: () => root.renameRequested(desktop.id) },
            { label: qsTr("Move to the left"), symbol: "left", disabled: !WindowPlaces.available || place <= 0,
                run: () => WindowPlaces.moveDesktop(desktop.id, place - 1) },
            { label: qsTr("Move to the right"), symbol: "right", disabled: !WindowPlaces.available || place === Shell.desktopCount - 1,
                run: () => WindowPlaces.moveDesktop(desktop.id, place + 1) },
            line,
            ...Wallpapers.ids.map(id => ({ label: qsTr("Wallpaper %1").arg(Wallpapers.names[id]), symbol: own === id ? "check" : "wall",
                run: () => {
                    Desktop.setDesktopWallpaper(desktop.id, id)
                    Desktop.wallpaperPerDesktop = true
                } })),
            line,
            { label: qsTr("Remove desktop"), symbol: "trash", danger: true, disabled: Shell.desktopCount < 2, run: () => Shell.removeDesktop(desktop.id) }
        ]
    }
    // Of a program in the background, one level at a time. "menu" is its ProgramMenu.
    function ofProgram(name, lines, enter, menu, choose) {
        return [
            ...(name !== "" ? [{ label: qsTr("Back"), symbol: "left", run: () => {
                enter()
                menu.back()
            } }, line] : []),
            ...lines.map(one => one.separator ? line : { label: one.label, symbol: one.inside ? "right" : "", checked: one.checked, disabled: one.disabled,
                run: () => {
                    if (one.inside) {
                        enter()
                        menu.enter(one.id, one.label)
                    } else {
                        choose(one.id)
                    }
                } })
        ]
    }
    function ofBackground(from) {
        return [
            ...news(),
            { label: qsTr("Paste"), symbol: "paste", keys: qsTr("Ctrl V"), disabled: FileClipboard.files.length === 0 || !works.hasFolder,
                run: () => Errands.paste(works.folder) },
            line,
            { label: qsTr("Arrange by name"), symbol: "sort", disabled: works.icons === null, run: () => works.icons.places.arrange("name") },
            { label: qsTr("Arrange by type"), symbol: "grid", disabled: works.icons === null, run: () => works.icons.places.arrange("type") },
            { label: qsTr("Align to the grid"), checked: Desktop.iconsAligned, run: () => Desktop.iconsAligned = !Desktop.iconsAligned },
            line,
            { label: qsTr("Show the clock"), checked: Desktop.clock, run: () => Desktop.clock = !Desktop.clock },
            { label: qsTr("Show what comes next"), checked: Desktop.agenda, run: () => Desktop.agenda = !Desktop.agenda },
            { label: qsTr("Show the performance"), checked: Desktop.performance, run: () => Desktop.performance = !Desktop.performance },
            line,
            styles(from),
            wallpaper(from),
            newDesktop()
        ]
    }
    // Of a widget of the desktop, by the name of its preference.
    function ofWidget(widget, from) {
        return [
            { label: qsTr("Remove from the desktop"), symbol: "x", run: () => removeWidget(widget) },
            line,
            settings("look", qsTr("Widgets…"), "sliders", from)
        ]
    }
    function removeWidget(widget) {
        Desktop[widget] = false
        messageRequested(qsTr("Removed. To have it again: Settings, Appearance"))
    }
    function ofBarPlace(from) {
        const position = Desktop.arrangement.barPosition
        return [
            { label: qsTr("Bar at the top"), checked: position === "top", run: () => Desktop.arrangement.barPosition = "top" },
            { label: qsTr("Bar at the bottom"), checked: position === "bottom", run: () => Desktop.arrangement.barPosition = "bottom" },
            { label: qsTr("Join with the dock"), checked: false, run: () => Desktop.arrangement.barPosition = "off" },
            line,
            settings("bar", qsTr("Bar settings…"), "sliders", from)
        ]
    }
    function ofDock(from) {
        const arrangement = Desktop.arrangement
        const place = (position, label) => ({ label: label, checked: arrangement.dockPosition === position, run: () => Desktop.arrangement.dockPosition = position })
        return [
            { label: qsTr("Magnify under the pointer"), checked: arrangement.dockMagnifies, run: () => Desktop.arrangement.dockMagnifies = !arrangement.dockMagnifies },
            { label: qsTr("Hide automatically"), checked: arrangement.dockHides, run: () => Desktop.arrangement.dockHides = !arrangement.dockHides },
            line,
            place("bottom", qsTr("Dock at the bottom")),
            place("left", qsTr("Dock on the left")),
            place("right", qsTr("Dock on the right")),
            place("top", qsTr("Dock at the top")),
            line,
            // Where the bar was joined with it, this is the only way back.
            ...(arrangement.barPosition === "off" ? [{ label: qsTr("Separate the bar"), symbol: "up", run: () => Desktop.arrangement.barPosition = "top" }] : []),
            settings("dock", qsTr("Dock settings…"), "sliders", from)
        ]
    }
}
