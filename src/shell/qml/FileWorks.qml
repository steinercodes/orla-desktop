import QtQuick
import Orla.Files
import Orla.Services
import Orla.Shell

// What the desktop, the dock, the launcher and the bar do with files, and what they ask and tell about it.
QtObject {
    id: root

    // The windows that the activation comes from: a program only comes to the front for one that the person has just used.
    property Window from: null
    // The window with the files of the desktop, and those, or null while they are not shown.
    property Window desktop: null
    property DesktopIcons icons: null
    // Empty when this person has none: then nothing is put on the desktop.
    readonly property url folder: Places.folder("desktop")
    readonly property bool hasFolder: folder.toString() !== ""
    // The person writes the name of the next one that is made here.
    property bool makes: false

    readonly property FileCaseQuestion conflict: FileCaseQuestion {}
    readonly property FileAskQuestion asked: FileAskQuestion {}
    readonly property FileOpenQuestion chosen: FileOpenQuestion { onPicked: offer.open(root.from) }
    readonly property FileFactsQuestion facts: FileFactsQuestion {}
    readonly property list<Question> questions: [conflict, asked, chosen, facts]

    signal message(text: string)

    // What a file opened from the shell does: F.openNode of design/orla-core.js.
    function open(entries, window) {
        from = window
        entries.filter(entry => entry.folder && !entry.broken).forEach((entry, index) => Shell.openFolder(entry.url, window, index > 0))
        const others = entries.filter(entry => !entry.folder || entry.broken)
        if (others.length > 0) {
            FileOpener.open(others, window)
        }
    }
    function openPlace(url, window) {
        Shell.openFolder(url, window)
    }
    // On the desktop, and its name is written next.
    function make(isFolder) {
        makes = icons !== null
        if (isFolder) {
            FileOperations.createFolder(folder, qsTr("New folder"))
        } else {
            FileOperations.createText(folder, qsTr("New document.txt"))
        }
    }
    function makeShortcut(entry) {
        FileOperations.createShortcut(folder, entry.application, entry.name)
    }
    function ofEntries(entries, window) {
        from = window
        return menus.forEntries(entries, false)
    }
    // One that the launcher found. "opened" is for what makes the launcher useless.
    function ofFound(entry, window, opened) {
        from = window
        const leaving = run => () => {
            run()
            opened()
        }
        return [
            { label: qsTr("Open"), symbol: "open", run: leaving(() => open([entry], window)) },
            ...(entry.folder || entry.broken ? [] : [{ label: qsTr("Open with…"), symbol: "windows", run: leaving(() => chosen.ask([entry])) }]),
            { label: qsTr("Show in its folder"), symbol: "folder", run: leaving(() => Shell.openFolder(entry.url, window)) },
            { separator: true },
            { label: qsTr("Properties"), symbol: "info", run: leaving(() => facts.show([entry], -1)) }
        ]
    }
    function ofTrash(window) {
        from = window
        return menus.forPlace({ id: "trash", url: Places.trash })
    }
    // A key of the desktop that is not of the pointer or of the order. Returns whether it did something.
    function press(event, window) {
        const selection = icons.selection
        const control = event.modifiers & Qt.ControlModifier
        const shift = event.modifiers & Qt.ShiftModifier
        const alt = event.modifiers & Qt.AltModifier
        from = window
        if (control && !alt) {
            switch (event.key) {
            case Qt.Key_A:
                icons.selectAll()
                return true
            case Qt.Key_C:
            case Qt.Key_X:
                Errands.take(selection, event.key === Qt.Key_X)
                return true
            case Qt.Key_V:
                Errands.paste(icons.folder)
                return true
            case Qt.Key_N:
                if (shift) {
                    make(true)
                }
                return shift !== 0
            }
        }
        switch (event.key) {
        case Qt.Key_Return:
        case Qt.Key_Enter:
            if (!event.isAutoRepeat && selection.length > 0) {
                if (alt) {
                    facts.show(selection, icons.files.selectedItems)
                } else {
                    open(selection, window)
                }
            }
            return true
        case Qt.Key_F2:
            if (selection.length > 0) {
                icons.rename(selection[0].url)
            }
            return true
        case Qt.Key_Delete:
        case Qt.Key_Backspace:
            if (!event.isAutoRepeat && selection.length > 0) {
                if (shift && event.key === Qt.Key_Delete) {
                    asked.ask(Errands.erasing(selection))
                } else {
                    Errands.trash(selection)
                }
            }
            return true
        }
        return icons.press(event)
    }

    readonly property FileMenus menus: FileMenus {
        onOpenWanted: entries => root.open(entries, root.from)
        onOpenWithWanted: entries => root.chosen.ask(entries)
        onRenameWanted: url => root.icons?.rename(url)
        onTrashWanted: entries => Errands.trash(entries)
        onEraseWanted: entries => root.asked.ask(Errands.erasing(entries))
        onEmptyWanted: root.asked.ask(Errands.emptying())
        onPropertiesWanted: entries => root.facts.show(entries, root.icons?.files.selectedItems ?? -1)
        onPlaceWanted: entry => Shell.openFolder(entry.url, root.from)
        onWindowWanted: url => Shell.openFolder(url, root.from, true)
    }
    readonly property Connections errands: Connections {
        target: Errands
        function onSaid(text) { root.message(text) }
        function onWarned(text) { root.message(text) }
    }
    readonly property Connections works: Connections {
        target: FileOperations
        function onMade(files) { root.icons?.settle(files) }
        function onCreated(file) {
            if (root.makes && root.icons !== null) {
                root.makes = false
                // The keyboard has to be there for it, also when this came from a menu of the bar.
                root.desktop?.requestActivate()
                root.icons.awaitName(file)
            } else {
                root.message(qsTr("%1 is on the desktop").arg(Places.entryOf(file).name))
            }
        }
        function onFailed() { root.makes = false }
        function onShortcutMade() { root.message(qsTr("Shortcut created")) }
    }
    readonly property Connections programs: Connections {
        target: FileOpener
        function onChooseFor(files) { root.chosen.ask(files) }
    }
}
