import QtQuick
import Orla
import Orla.Files

// The files that a program asks for: some to open, a folder, or a name to save with. The prototype has no such window, so
// it is that of the files, without the information (spec 0027).
FilesWindow {
    id: root

    required property FileChoice choice

    readonly property string kind: choice.request.kind
    readonly property bool wantsFolder: kind === "folder" || kind === "saveIn"

    // As in the other questions of the portals. What a person was still typing in the program, when this window came over
    // it, does not give anything to that program.
    property int readingTime: 600
    property bool isRead: false

    // The name of a file in another folder, which was found or written: the person goes there first, to see what is
    // going to be replaced.
    function isElsewhere(entries) {
        return kind === "save" && entries.length === 1 && !entries[0].folder && !Places.same(Places.parentOf(entries[0].url), trip.folder)
    }
    function answer() {
        if (!isRead) {
            return
        }
        if (isElsewhere(selection)) {
            visit(selection[0].url, false)
        } else {
            choice.accept()
        }
    }
    function openEntries(entries) {
        if (entries.length === 0) {
            if (wantsFolder) {
                answer()
            }
        } else if (entries.length === 1 && entries[0].folder && !entries[0].broken) {
            enter(entries[0].url)
        } else if (wantsFolder) {
            message.say(qsTr("Choose a folder"))
        } else if (entries.some(entry => !entry.folder && !choice.filter.takes(entry.name))) {
            message.say(qsTr("This is not one of the files that the application takes"))
        } else if (isElsewhere(entries)) {
            visit(entries[0].url, false)
        } else {
            choice.selection = entries
            answer()
        }
    }

    choosing: true
    several: choice.request.several && (kind === "file" || kind === "folder")
    filter: choice.filter
    onlyFolders: wantsFolder
    showsRecent: kind === "file"
    emptyWords: wantsFolder ? { title: qsTr("There are no folders in here"), text: "" }
        : !choice.filter.all ? { title: qsTr("There is nothing of this kind in here"), text: qsTr("The other files do not appear.") }
        : { title: qsTr("This folder is empty"), text: "" }
    title: choice.request.title
    ownPress: event => {
        if (event.key === Qt.Key_Escape) {
            root.choice.cancel()
            return true
        }
        // The keys that select a file or a folder wait for a pause. A new name can be written at once.
        if (!isRead && kind !== "save") {
            reading.restart()
            return true
        }
        return false
    }
    onOpenWanted: entries => openEntries(entries)
    onMenuWanted: (entries, x, y, byKeyboard) => openMenu(entries.length > 0
        ? menus.forChoice(entries, isSearching || showsHome) : menus.forChoiceSpace(), x, y, byKeyboard)
    onClosing: choice.cancel()
    Component.onCompleted: {
        const documents = Places.folder("documents")
        const wanted = choice.request.folder
        visit(wanted.toString() !== "" ? wanted : documents.toString() !== "" ? documents : Places.home, true)
        if (kind === "save") {
            foot.writeName()
        } else {
            page.focusFiles(false)
        }
    }

    under: ChoiceBar {
        id: foot

        width: parent.width
        choice: root.choice
        where: root.kind === "file" ? root.selection.length > 1 ? qsTr("%n selected", "", root.selection.length) : ""
            : root.kind === "folder" && root.selection.length > 0 ? root.selection.map(entry => entry.name).join(", ") : root.folderName
        onAccepted: root.answer()
        onRenamed: root.page.clearSelection()
        onListWanted: (button, lines) => root.options.openUnder(button, lines)
    }

    Timer {
        id: reading

        interval: root.readingTime
        running: root.active && !root.isRead
        onTriggered: root.isRead = true
    }
    Binding {
        target: root.choice
        property: "folder"
        value: root.trip.folder
    }
    Binding {
        target: root.choice
        property: "selection"
        value: root.selection
    }
    Connections {
        target: root.choice
        function onEntered(folder) { root.enter(folder) }
        function onReplacing(name) {
            root.questions.ask({ title: qsTr("Replace “%1”?").arg(name), text: qsTr("There is already a file with this name in “%1”. What is in it will be lost.").arg(root.folderName),
                confirmation: qsTr("Replace"), danger: true, run: () => root.choice.replace() })
        }
        function onChosen() { root.close() }
        function onCanceled() { root.close() }
    }
    FileMenus {
        id: menus

        onOpenWanted: entries => root.openEntries(entries)
        onRenameWanted: url => root.rename(url)
        onFolderWanted: root.make(true)
        onPlaceWanted: entry => root.visit(entry.url, false)
    }
}
