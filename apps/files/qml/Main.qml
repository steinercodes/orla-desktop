import QtQuick
import Orla
import Orla.App
import Orla.Files

// The window of the application: design/Arquivos.dc.html.
FilesWindow {
    id: root

    // What the information is about: what is selected, or the folder.
    readonly property var subjects: {
        if (selection.length > 0) {
            return selection
        }
        // It changes with what is inside of it.
        return count >= 0 ? [Places.entryOf(trip.folder)] : []
    }
    property bool isNew: true
    // Another program could ask for as many as it wants.
    readonly property int mostFolders: 5

    // What another program shows to the person: in this window when it already has the folder, or else in a new one.
    // The purpose is "select" or "properties", which is only about one folder.
    function pointAll(addresses, purpose, isFirst) {
        const entries = addresses.map(address => Places.entryOf(address)).filter(entry => entry.kind !== "")
        if (entries.length === 0) {
            // What a browser downloaded may be somewhere else by now. Its folder is still a good place to look.
            const folder = Places.parentOf(addresses[0])
            if (Places.entryOf(folder).folder) {
                visit(folder, isFirst)
            }
            message.say(qsTr("I did not find this address"))
            return
        }
        const groups = []
        for (const entry of entries) {
            const folder = Places.parentOf(entry.url)
            const group = groups.find(one => Places.same(one.folder, folder))
            if (group !== undefined) {
                group.entries.push(entry)
            } else if (groups.length < (purpose === "select" ? mostFolders : 1)) {
                groups.push({ folder: folder, entries: [entry] })
            }
        }
        const own = isFirst ? groups[0] : groups.find(group => Places.same(group.folder, trip.folder))
        for (const group of groups) {
            if (group !== own) {
                App.openWindow(group.entries.map(entry => entry.url.toString()), purpose)
            }
        }
        if (own !== undefined) {
            point(own.entries, isFirst)
            if (purpose === "properties") {
                Qt.callLater(facts.show, own.entries)
            }
        }
    }
    function openEntries(entries) {
        if (entries.length === 0) {
            return
        }
        if (Places.isInTrash(entries[0].url) && !Places.isPlace(entries[0].url)) {
            questions.ask({ title: qsTr("This item is in the trash"), text: qsTr("Restore “%1” to be able to open it.").arg(entries[0].name),
                confirmation: qsTr("Restore"), run: () => FileOperations.restore([entries[0]]) })
            return
        }
        const folders = entries.filter(entry => entry.folder && !entry.broken)
        const others = entries.filter(entry => !entry.folder || entry.broken)
        if (entries.length === 1 && folders.length === 1) {
            bar.search = ""
            trip.go(folders[0].url)
            return
        }
        folders.forEach(folder => App.openWindow([folder.url.toString()]))
        if (others.length > 0) {
            FileOpener.open(others, root)
        }
    }
    function askErase(entries) {
        const question = Errands.erasing(entries)
        if (question !== null) {
            questions.ask(question)
        }
    }
    function askEmpty() {
        const question = Errands.emptying()
        if (question !== null) {
            questions.ask(question)
        }
    }
    function restore() {
        let entries = selection
        if (entries.length === 0) {
            entries = []
            for (let row = 0; row < TrashCan.count; ++row) {
                entries.push(TrashCan.entry(row))
            }
        }
        FileOperations.restore(entries)
    }

    title: trip.isHome ? qsTr("Files") : folderName
    onRequested: given => {
        const isFirst = isNew
        isNew = false
        if (given.length === 0) {
            return
        }
        if (App.purpose !== "") {
            pointAll(given, App.purpose, isFirst)
        } else {
            visit(given[0], isFirst)
        }
    }
    onOpenWanted: entries => openEntries(entries)
    onMenuWanted: (entries, x, y, byKeyboard) => openMenu(entries.length > 0
        ? menus.forEntries(entries, isSearching || showsHome) : menus.forSpace(trip.folder, target), x, y, byKeyboard)
    onPlaceMenuWanted: (place, x, y, byKeyboard) => openMenu(menus.forPlace(place), x, y, byKeyboard)
    ownPress: event => {
        const control = event.modifiers & Qt.ControlModifier
        const shift = event.modifiers & Qt.ShiftModifier
        const alt = event.modifiers & Qt.AltModifier
        if (control && !alt) {
            switch (event.key) {
            case Qt.Key_C:
            case Qt.Key_X:
                if (root.selection.length > 0 && !root.inTrash) {
                    Errands.take(root.selection, event.key === Qt.Key_X)
                }
                return true
            case Qt.Key_V:
                if (!root.inTrash) {
                    Errands.paste(root.target)
                }
                return true
            case Qt.Key_N:
                if (!shift) {
                    App.openWindow([root.trip.folder.toString()])
                    return true
                }
            }
            return false
        }
        switch (event.key) {
        case Qt.Key_Return:
        case Qt.Key_Enter:
            if (alt && root.selection.length > 0) {
                if (!event.isAutoRepeat) {
                    facts.show(root.selection)
                }
                return true
            }
            return false
        case Qt.Key_Delete:
            if (event.isAutoRepeat || root.selection.length === 0) {
                return true
            }
            if (root.inTrash || shift) {
                root.askErase(root.selection)
            } else {
                Errands.trash(root.selection)
            }
            return true
        }
        return false
    }

    over: TrashBar {
        width: parent.width
        visible: root.trip.isTrash && !root.isSearching && TrashCan.count > 0
        someSelected: root.selection.length > 0
        onRestoreWanted: root.restore()
        onEmptyWanted: root.askEmpty()
    }
    beside: InfoPanel {
        id: panel

        height: parent.height
        visible: FilePreferences.info && !root.isMedium
        entries: root.subjects
        size: amount.isAsked ? amount : null
        items: root.selection.length === 1 ? root.files.selectedItems : root.selection.length === 0 ? root.count : -1
        canOpen: root.selection.length === 1
        onOpenWanted: root.openEntries(root.selection)
    }
    under: FootBar {
        width: parent.width
        status: root.showsHome ? qsTr("Start") : root.isSearching && root.isCut ? qsTr("The first %1").arg(FileTexts.items(root.files.count)) : FileTexts.items(root.files.count)
        selection: root.selection.length === 0 || root.isNarrow ? ""
            : qsTr("%n selected", "", root.selection.length) + ", " + FileFacts.sizeOf(amount)
    }

    QtObject {
        id: amount

        readonly property bool isKnown: root.selection.length > 0 && root.selection.every(entry => !entry.folder)
        readonly property real bytes: isKnown ? root.selection.reduce((sum, entry) => sum + entry.size, 0) : meter.bytes
        readonly property bool measuring: !isKnown && (meter.measuring || pause.running)
        // The whole home, or what is in the trash, is not read each time that somebody looks at it.
        readonly property bool isAsked: root.selection.length > 0 || (!root.trip.isHome && !root.inTrash)
    }
    FolderSize {
        id: meter

        files: amount.isKnown || !amount.isAsked ? [] : root.selection.length > 0 ? root.selection.map(entry => entry.url) : panel.visible ? [root.trip.folder] : []
        // Not of each one that the person only goes through.
        onFilesChanged: pause.restart()
    }
    Timer {
        id: pause

        interval: 200
        onTriggered: meter.measure()
    }
    FileMenus {
        id: menus

        onOpenWanted: entries => root.openEntries(entries)
        onOpenWithWanted: entries => openWith.ask(entries)
        onRenameWanted: url => root.rename(url)
        onTrashWanted: entries => Errands.trash(entries)
        onEraseWanted: entries => root.askErase(entries)
        onEmptyWanted: root.askEmpty()
        onPropertiesWanted: entries => facts.show(entries)
        onWindowWanted: url => App.openWindow([url.toString()])
        onFolderWanted: root.make(true)
        onTextWanted: root.make(false)
        onAllWanted: root.page.selectAll()
        onPlaceWanted: entry => root.visit(entry.url, false)
    }
    Connections {
        target: FileOpener
        enabled: App.front === root
        function onChooseFor(files) { openWith.ask(files) }
    }
    FactsDialog {
        id: facts

        items: entries.length !== 1 || !entries[0].folder ? -1
            : Places.same(entries[0].url, root.trip.folder) ? root.count
            : root.selection.length === 1 && Places.same(entries[0].url, root.selection[0].url) ? root.files.selectedItems : -1
    }
    OpenWithDialog {
        id: openWith

        onPicked: subject => subject.open(root)
    }
}
