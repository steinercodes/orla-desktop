import QtQml
import Orla.Files

// F.menuItem and F.menuSpace of design/orla-core.js, with what files of a computer also need. Each line runs on what was
// selected when the menu opened.
QtObject {
    id: root

    signal openWanted(entries: var)
    signal openWithWanted(entries: var)
    signal renameWanted(url: url)
    signal trashWanted(entries: var)
    signal eraseWanted(entries: var)
    signal emptyWanted()
    signal propertiesWanted(entries: var)
    signal folderWanted()
    signal textWanted()
    signal allWanted()
    signal placeWanted(entry: var)
    signal windowWanted(url: url)

    readonly property var line: ({ separator: true })

    function forEntries(entries, tellsPlace) {
        const one = entries.length === 1 ? entries[0] : null
        if (Places.isInTrash(entries[0].url)) {
            return [
                { label: qsTr("Restore"), symbol: "restart", run: () => FileOperations.restore(entries) },
                { label: qsTr("Properties"), symbol: "info", run: () => propertiesWanted(entries) },
                line,
                { label: qsTr("Erase for good"), symbol: "trash", danger: true, run: () => eraseWanted(entries) }
            ]
        }
        // The folders that every person has stay where they are.
        const fixed = entries.some(entry => Places.isPlace(entry.url))
        const folder = Places.parentOf(entries[0].url)
        return [
            { label: qsTr("Open"), symbol: "open", keys: qsTr("Enter"), run: () => openWanted(entries) },
            ...(one?.folder ? [{ label: qsTr("Open in a new window"), symbol: "windows", run: () => windowWanted(one.url) }] : []),
            ...(entries.some(entry => entry.folder || entry.kind === "application" || entry.broken) ? []
                : [{ label: qsTr("Open with…"), symbol: "windows", run: () => openWithWanted(entries) }]),
            ...(one && tellsPlace ? [{ label: qsTr("Show in its folder"), symbol: "folder", run: () => placeWanted(one) }] : []),
            ...(one && OwnWallpapers.takes(one.url) ? [{ label: qsTr("Use as wallpaper"), symbol: "wall", run: () => Errands.useAsWallpaper(one.url) }] : []),
            line,
            { label: qsTr("Cut"), symbol: "cut", keys: qsTr("Ctrl X"), disabled: fixed, run: () => Errands.take(entries, true) },
            { label: qsTr("Copy"), symbol: "copy", keys: qsTr("Ctrl C"), disabled: fixed, run: () => Errands.take(entries, false) },
            ...(one?.folder ? [{ label: qsTr("Paste in here"), symbol: "paste", disabled: FileClipboard.files.length === 0, run: () => Errands.paste(one.url) }] : []),
            ...(fixed ? [] : [{ label: qsTr("Duplicate"), symbol: "copy", run: () => FileOperations.duplicate(entries.map(entry => entry.url)) }]),
            line,
            ...(one ? [{ label: qsTr("Rename"), symbol: "edit", keys: "F2", disabled: fixed, run: () => renameWanted(one.url) }] : []),
            { label: qsTr("Move to the trash"), symbol: "trash", keys: qsTr("Del"), danger: true, disabled: fixed, run: () => trashWanted(entries) },
            line,
            { label: qsTr("Properties"), symbol: "info", run: () => propertiesWanted(entries) }
        ]
    }
    // Where a person only chooses files for another program.
    function forChoice(entries, tellsPlace) {
        const one = entries.length === 1 ? entries[0] : null
        return [
            { label: one?.folder ? qsTr("Open") : qsTr("Choose"), symbol: one?.folder ? "open" : "check", keys: qsTr("Enter"), run: () => openWanted(entries) },
            ...(one && tellsPlace ? [{ label: qsTr("Show in its folder"), symbol: "folder", run: () => placeWanted(one) }] : []),
            ...(one && !Places.isPlace(one.url) ? [line, { label: qsTr("Rename"), symbol: "edit", keys: "F2", run: () => renameWanted(one.url) }] : [])
        ]
    }
    function forChoiceSpace() {
        const isGrid = FilePreferences.view === "grid"
        return [
            { label: qsTr("New folder"), symbol: "newFolder", run: () => folderWanted() },
            line,
            { label: isGrid ? qsTr("See as a list") : qsTr("See as a grid"), symbol: isGrid ? "list" : "grid", run: () => FilePreferences.view = isGrid ? "list" : "grid" },
            { label: qsTr("Show the hidden ones"), keys: qsTr("Ctrl H"), checked: FilePreferences.hidden, run: () => FilePreferences.hidden = !FilePreferences.hidden }
        ]
    }
    // One of the side or of the start.
    function forPlace(place) {
        if (place.id !== "trash") {
            return forEntries([Places.entryOf(place.url)], false)
        }
        return [
            { label: qsTr("Open"), symbol: "open", run: () => openWanted([Places.entryOf(place.url)]) },
            { label: qsTr("Open in a new window"), symbol: "windows", run: () => windowWanted(place.url) },
            line,
            emptying()
        ]
    }
    function emptying() {
        return { label: qsTr("Empty the trash"), symbol: "trash", danger: true, disabled: TrashCan.count === 0, run: () => emptyWanted() }
    }
    // Where there is nothing. "folder" is the one that is shown, and "target" the one where new things go.
    function forSpace(folder, target) {
        if (Places.isInTrash(folder)) {
            return [emptying()]
        }
        const isGrid = FilePreferences.view === "grid"
        return [
            { label: qsTr("New folder"), symbol: "newFolder", run: () => folderWanted() },
            { label: qsTr("New text document"), symbol: "doc", run: () => textWanted() },
            line,
            { label: qsTr("Paste"), symbol: "paste", keys: qsTr("Ctrl V"), disabled: FileClipboard.files.length === 0, run: () => Errands.paste(target) },
            { label: qsTr("Select everything"), symbol: "check", keys: qsTr("Ctrl A"), run: () => allWanted() },
            line,
            { label: isGrid ? qsTr("See as a list") : qsTr("See as a grid"), symbol: isGrid ? "list" : "grid", run: () => FilePreferences.view = isGrid ? "list" : "grid" },
            { label: qsTr("Properties"), symbol: "info", run: () => propertiesWanted([Places.entryOf(folder)]) }
        ]
    }
    function forSorting() {
        const choice = (label, sorting) => ({ label: label, checked: FilePreferences.sorting === sorting, run: () => FilePreferences.sorting = sorting })
        return [
            choice(qsTr("Name"), "name"), choice(qsTr("Type"), "type"), choice(qsTr("Most recent"), "date"), choice(qsTr("Size"), "size"),
            line,
            { label: qsTr("Show the hidden ones"), keys: qsTr("Ctrl H"), checked: FilePreferences.hidden, run: () => FilePreferences.hidden = !FilePreferences.hidden }
        ]
    }
}
