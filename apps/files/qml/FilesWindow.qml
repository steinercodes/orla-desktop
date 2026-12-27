pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Orla
import Orla.App
import Orla.Files
import Orla.Services

// What every window with files has: the places at the side, the address, the search, and the files of a folder or those
// that were found, as in design/Arquivos.dc.html. What opens, and what is around the files, is of each window.
AppWindow {
    id: root

    // To answer another program: nothing is dragged or let go, and what is in the trash is not offered.
    property bool choosing: false
    // Whether more than one can be selected.
    property bool several: true
    // Which files there are, for a choice.
    property alias filter: inside.filter
    property alias onlyFolders: inside.onlyFolders
    property bool showsRecent: true
    // What to say without any file: { title, text }, or null for the usual one.
    property var emptyWords: null
    // What a window has over the files, beside of them and under them. One that is not visible takes no room.
    property alias over: overPlace.data
    property alias beside: besidePlace.data
    property alias under: underPlace.data
    // A key that this window has before the others: it gets the event, and returns whether it did something.
    property var ownPress: null

    readonly property bool isSearching: tools.search.trim() !== ""
    readonly property bool showsHome: route.isHome && !isSearching
    readonly property bool inTrash: Places.isInTrash(route.folder)
    readonly property FileList files: isSearching ? found : inside
    readonly property var selection: view.selection
    readonly property alias trip: route
    readonly property alias page: view
    readonly property alias bar: tools
    readonly property alias message: told
    readonly property alias options: menu
    readonly property alias questions: asked
    // Of a search that found too many.
    readonly property alias isCut: found.cut
    // Where new things and what is pasted go. At the start, to the documents, as in the prototype.
    readonly property url target: {
        const documents = Places.folder("documents")
        return route.isHome && documents.toString() !== "" ? documents : route.folder
    }
    readonly property var drive: side.discOf(route.folder)
    // Where the last one was, for when it is not there any more.
    property string lastDrive: ""
    readonly property string folderName: drive !== undefined && Places.same(Places.urlOf(drive.folder), route.folder) ? drive.name : Places.nameOf(route.folder)
    // At the start, the places are apart from the rest.
    readonly property int count: inside.count + (route.isHome ? Places.all.length - 2 : 0)

    // This window asked for a disc to be opened, or for something new.
    property bool waitsForDisc: false
    property bool makes: false
    property url fresh: ""
    // Once the folder is here: how far it was scrolled, where the person comes from, and whether the keyboard was there.
    property var returning: null

    // With Enter, twice with the pointer, or by writing its address.
    signal openWanted(entries: var)
    // For these, or for the folder itself. "place" is one of the side or of the start.
    signal menuWanted(entries: var, x: real, y: real, byKeyboard: bool)
    signal placeMenuWanted(place: var, x: real, y: real, byKeyboard: bool)

    // Shows this folder, or the folder of this file with it selected.
    function visit(url, isFirst) {
        const entry = Places.entryOf(url)
        if (entry.kind === "") {
            told.say(qsTr("I did not find this address"))
            return false
        }
        const folder = entry.folder ? url : Places.parentOf(url)
        tools.search = ""
        if (isFirst) {
            route.begin(folder)
        } else {
            route.go(folder)
        }
        if (!entry.folder) {
            inside.await([url])
        }
        return true
    }
    // These, selected in their folder, which has to be the same one for all of them.
    function point(entries, isFirst) {
        const parent = Places.parentOf(entries[0].url)
        // Nothing is above the root of the disc.
        const folder = parent.toString() !== "" ? parent : entries[0].url
        tools.search = ""
        if (isFirst) {
            route.begin(folder)
        } else {
            route.go(folder)
        }
        inside.await(entries.map(entry => entry.url))
        if (!FilePreferences.hidden && entries.every(entry => entry.hidden)) {
            told.say(qsTr("This is a hidden file. Ctrl + H shows it"))
        }
    }
    function enter(url) {
        tools.search = ""
        view.clearSelection()
        route.go(url)
    }
    function make(isFolder) {
        tools.search = ""
        route.go(target)
        makes = true
        if (isFolder) {
            FileOperations.createFolder(target, qsTr("New folder"))
        } else {
            FileOperations.createText(target, qsTr("New document.txt"))
        }
    }
    function rename(url) {
        if (!Places.isPlace(url) && !Places.isInTrash(url)) {
            view.rename(url)
        }
    }
    function openDisc(disc) {
        if (disc.folder !== "") {
            route.go(Places.urlOf(disc.folder))
            return
        }
        waitsForDisc = true
        if (disc.state !== "locked") {
            Discs.open(disc.id)
            return
        }
        asked.ask({ title: qsTr("Open %1").arg(disc.name), text: qsTr("This disc is protected. Orla does not keep its password."),
            label: qsTr("Password of the disc"), secret: true, confirmation: qsTr("Open"), length: 512, run: text => {
                Discs.open(disc.id)
                Discs.unlock(text)
            } })
    }
    function openMenu(lines, x, y, byKeyboard) {
        menu.openAt(x, y, lines, byKeyboard ? activeFocusItem : null, byKeyboard)
    }
    // A question of an operation, in the window that the person uses.
    function answerQuestion() {
        const question = FileOperations.question
        if (question.kind === "" || App.front !== root) {
            return
        }
        inquiry.ask(question)
    }
    function look() {
        if (route.isHome) {
            latest.look()
        }
        if (isSearching) {
            found.look()
        }
        files.recount()
        Storage.look()
    }
    // Something of this folder: it is shown as soon as the folder has it.
    function expect(urls) {
        if (isSearching) {
            found.await(urls)
        } else if (Errands.isIn(urls, route.folder)) {
            inside.await(urls)
        }
    }
    function settle() {
        if (returning === null || inside.loading) {
            return
        }
        const back = returning
        returning = null
        view.scrolled = back.top
        const row = inside.rowOf(back.from)
        if (row >= 0) {
            inside.moveTo(row)
            view.reveal(view.areas[view.areas.length - 1], row)
        }
        if (back.focused) {
            view.focusFiles(back.byKeyboard)
        }
    }
    // Returns whether the key did something.
    function press(event) {
        if (root.ownPress?.(event)) {
            return true
        }
        const control = event.modifiers & Qt.ControlModifier
        const shift = event.modifiers & Qt.ShiftModifier
        const alt = event.modifiers & Qt.AltModifier
        if (control && !alt) {
            switch (event.key) {
            case Qt.Key_A:
                view.selectAll()
                return true
            case Qt.Key_F:
                tools.focusSearch()
                return true
            case Qt.Key_H:
                FilePreferences.hidden = !FilePreferences.hidden
                return true
            case Qt.Key_L:
                tools.write()
                return true
            case Qt.Key_N:
                if (shift && !inTrash) {
                    make(true)
                    return true
                }
                return false
            }
        }
        if (alt && !control) {
            switch (event.key) {
            case Qt.Key_Left:
                route.move(-1)
                return true
            case Qt.Key_Right:
                route.move(1)
                return true
            case Qt.Key_Up:
                route.up()
                return true
            }
        }
        switch (event.key) {
        case Qt.Key_Return:
        case Qt.Key_Enter:
            if (!event.isAutoRepeat) {
                openWanted(selection)
            }
            return true
        case Qt.Key_F2:
            if (selection.length > 0) {
                rename(selection[0].url)
            }
            return true
        case Qt.Key_F5:
            inside.reload()
            look()
            return true
        case Qt.Key_Backspace:
            route.up()
            return true
        case Qt.Key_Back:
            route.move(-1)
            return true
        case Qt.Key_Forward:
            route.move(1)
            return true
        }
        return view.press(event)
    }

    preferredSize: Qt.size(920, 580)
    onDriveChanged: {
        if (drive !== undefined) {
            lastDrive = drive.folder
        }
    }
    Component.onCompleted: {
        look()
        if (Herald.untold !== "") {
            told.say(Herald.untold)
            Herald.untold = ""
        }
        answerQuestion()
    }
    onActiveChanged: {
        if (active) {
            look()
        }
    }

    Journey {
        id: route

        drive: root.drive !== undefined ? Places.urlOf(root.drive.folder) : ""
        onLeaving: {
            keep(view.scrolled)
            root.returning = null
        }
        onArrived: (top, from) => {
            const focused = view.activeFocus
            tools.search = ""
            view.clearSelection()
            view.stopRenaming()
            root.returning = { top: top, from: from, focused: focused, byKeyboard: focused && view.currentArea().byKeyboard }
            Qt.callLater(root.settle)
            if (isHome) {
                latest.look()
            }
        }
    }
    FolderModel {
        id: inside

        foldersAlone: root.choosing
        folder: route.folder
        without: route.isHome ? Places.all.filter(one => one.id !== "home").map(one => one.url) : []
        sorting: FilePreferences.sorting
        // In the trash, nothing is left out of what will be erased.
        showsHidden: FilePreferences.hidden || root.inTrash
        onLoadingChanged: Qt.callLater(root.settle)
        onArrived: row => {
            const url = entry(row).url
            view.show(row)
            if (Places.same(root.fresh, url)) {
                root.fresh = ""
                view.rename(url)
            }
        }
        onProblemChanged: {
            // Another program took it away, or a disc was taken out.
            if (problem === "missing" && !route.isHome) {
                // Who ejects a disc, or takes it out, is told about the disc. Its folder may go away a little before it.
                if ((root.drive !== undefined && root.drive.step !== "ejecting") || root.lastDrive === "" || !Places.isInside(route.folder, root.lastDrive)) {
                    told.say(qsTr("This folder is not there any more"))
                }
                route.drop()
            } else if (problem === "file") {
                root.visit(route.folder, false)
            }
        }
    }
    FileSearch {
        id: found

        folder: route.folder
        text: tools.search.trim()
        sorting: FilePreferences.sorting
        showsHidden: FilePreferences.hidden || root.inTrash
        filter: inside.filter
        onlyFolders: inside.onlyFolders
        foldersAlone: inside.foldersAlone
    }
    RecentFiles {
        id: latest

        filter: inside.filter
    }

    Connections {
        target: FileOperations
        function onMade(files) {
            root.expect(files)
            root.look()
        }
        function onCreated(file) {
            if (root.makes) {
                root.makes = false
                root.fresh = file
            }
            root.expect([file])
        }
        function onTrashed() { root.look() }
        function onErased() { root.look() }
        function onFailed() {
            root.makes = false
            // It may have done a part of it.
            root.look()
        }
        function onQuestionChanged() { root.answerQuestion() }
    }
    Connections {
        target: FilePreferences
        enabled: App.front === root
        function onSaveFailed() { told.say(qsTr("The change could not be saved")) }
    }
    Connections {
        target: Herald
        enabled: App.front === root
        function onSaid(text) { told.say(text) }
    }
    Connections {
        target: Discs
        function onOpened(name, folder) {
            if (root.waitsForDisc) {
                root.waitsForDisc = false
                route.go(Places.urlOf(folder))
            }
        }
        function onAsked() {
            if (root.waitsForDisc && Discs.wrong) {
                root.waitsForDisc = false
                Discs.giveUp()
                told.say(qsTr("This password did not work. Check it and try again"))
            }
        }
        function onFailed() { root.waitsForDisc = false }
    }
    FileMenus { id: sorts }

    FocusScope {
        anchors.fill: parent
        focus: true
        Keys.onPressed: event => event.accepted = root.press(event)

        PlacesSide {
            id: side

            height: parent.height
            folder: root.isSearching ? "" : route.folder
            folded: root.isNarrow
            choosing: root.choosing
            onChosen: url => root.enter(url)
            onDiscChosen: disc => root.openDisc(disc)
            onPlaceMenuWanted: (place, x, y, byKeyboard) => root.placeMenuWanted(place, x, y, byKeyboard)
        }
        ContentSheet {
            anchors {
                fill: parent
                leftMargin: side.width
                topMargin: Theme.contentLine
                rightMargin: Theme.contentLine
                bottomMargin: Theme.contentLine
            }

            ToolBar {
                id: tools

                width: parent.width
                journey: route
                drive: root.drive
                narrow: root.isNarrow
                medium: root.isMedium
                choosing: root.choosing
                onChosen: url => root.enter(url)
                onWritten: path => {
                    const url = Places.find(path, route.folder)
                    if (url.toString() === "") {
                        told.say(qsTr("I did not find this address"))
                        return
                    }
                    stopWriting()
                    view.focusFiles(true)
                    const entry = Places.entryOf(url)
                    if (entry.folder) {
                        route.go(url)
                    } else {
                        root.openWanted([entry])
                    }
                }
                onFolderWanted: root.make(true)
                onSortingWanted: button => {
                    const place = button.mapToItem(null, 0, 0)
                    menu.openAt(place.x - Theme.sortMenuOffset, place.y + button.height + Theme.selectMenuGap, sorts.forSorting(), button, (button as T.Control).visualFocus)
                }
                onFilesWanted: {
                    view.focusFiles(true)
                    if (root.selection.length === 0 && root.files.count > 0) {
                        view.select(view.currentArea(), 0, FileList.Only)
                    }
                }
            }
            Slot {
                id: overPlace

                y: tools.height
                width: parent.width
                height: room.height
            }
            FilesPage {
                id: view

                y: tools.height + overPlace.height
                width: parent.width - besidePlace.width
                height: parent.height - y - underPlace.height
                focus: true
                files: root.files
                recent: latest
                home: root.showsHome
                inTrash: root.inTrash
                searching: root.isSearching
                target: root.showsHome || root.isSearching ? "" : route.folder
                choosing: root.choosing
                several: root.several
                withRecent: root.showsRecent
                emptyTitle: root.isSearching ? qsTr("Nothing with “%1”").arg(tools.search.trim())
                    : inside.problem === "denied" ? qsTr("You are not allowed to see this folder")
                    : inside.problem === "failed" ? qsTr("This folder could not be read")
                    : root.emptyWords?.title ?? (root.inTrash ? qsTr("The trash is empty") : qsTr("This folder is empty"))
                emptyText: root.isSearching ? route.isHome ? "" : qsTr("Try to search from the start.")
                    : inside.problem !== "" ? ""
                    : root.emptyWords?.text ?? (root.inTrash ? qsTr("What you delete appears here.") : qsTr("Drag files to here or create a folder."))
                onOpened: entries => root.openWanted(entries)
                onRenamed: (file, name) => FileOperations.rename(file, name)
                onMoved: place => route.go(place)
                onMenuWanted: (entries, x, y, byKeyboard) => root.menuWanted(entries, x, y, byKeyboard)
                onPlaceMenuWanted: (place, x, y, byKeyboard) => root.placeMenuWanted(place, x, y, byKeyboard)
            }
            Slot {
                id: besidePlace

                x: parent.width - width
                y: view.y
                width: room.width
                height: view.height
            }
            Slot {
                id: underPlace

                y: parent.height - height
                width: parent.width
                height: room.height
            }
        }
        // The side buttons of the mouse.
        MouseArea {
            anchors.fill: parent
            acceptedButtons: Qt.BackButton | Qt.ForwardButton
            onClicked: mouse => route.move(mouse.button === Qt.BackButton ? -1 : 1)
        }
    }
    AppMessage { id: told }
    AppMenu { id: menu }
    AskDialog { id: asked }
    CaseDialog { id: inquiry }

    // The room of the only thing in it, while that is visible.
    component Slot: Item {
        readonly property Item thing: children[0] ?? null
        readonly property size room: thing?.visible ? Qt.size(thing.width, thing.height) : Qt.size(0, 0)
    }
}
