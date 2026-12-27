pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Orla
import Orla.App
import Orla.Files
import Orla.Settings

// The window of the application: design/Notas.dc.html.
AppWindow {
    id: root

    readonly property alias file: document.file
    readonly property alias name: document.name
    readonly property bool isOpen: document.state === NoteDocument.Open

    property bool isNew: true
    // Nobody asked for a document: the first one of the list, once there is a list.
    property bool waitsForList: false
    // What this window asked the files for, and what comes back is for it: "make", "rename", "copy", "trash" or nothing.
    property string errand: ""
    // Another program could ask for as many as it wants.
    readonly property int mostWindows: 10

    function show(file) {
        waitsForList = false
        finder.active = false
        if (!document.open(file)) {
            message.say(qsTr("What you wrote could not be kept anywhere. Make some room on the disc first."))
            return false
        }
        return true
    }
    // The first one of the list, but not this one.
    function showFirst(except) {
        for (let row = 0; row < documents.count; ++row) {
            const note = documents.entry(row)
            if (!Places.same(note.url, except)) {
                show(note.url)
                return
            }
        }
        show("")
    }
    function tellRescued(names) {
        message.say(qsTr("A text that was not saved is in the documents now: %1").arg(names.join(", ")))
    }
    function make() {
        const place = Places.folder("documents")
        errand = "make"
        side.clearSearch()
        FileOperations.createText(place.toString() === "" ? Places.home : place, qsTr("Untitled.txt"))
    }
    // The files are changed only when the text is in them.
    function isSettled() {
        if (document.settle() && document.saved) {
            return true
        }
        message.say(qsTr("Save this document first"))
        return false
    }
    function rename(written) {
        let next = written.trim()
        // Without what tells the type, it would not be one of these documents anymore.
        if (next !== "" && !FileTexts.hasType(next)) {
            next += name.slice(FileTexts.lengthOfBase(name))
        }
        if (next === "" || next === name || !isSettled()) {
            bar.reset()
            return
        }
        errand = "rename"
        if (!FileOperations.rename(document.file, next)) {
            errand = ""
            bar.reset()
        }
    }
    function duplicate(file) {
        if (Places.same(file, document.file)) {
            if (!isSettled()) {
                return
            }
            errand = "copy"
        }
        FileOperations.duplicate([file])
    }
    function trash(file) {
        if (Places.same(file, document.file)) {
            if (!isSettled()) {
                return
            }
            errand = "trash"
        }
        FileOperations.trash([file])
    }
    function find(backwards) {
        const from = backwards ? page.field.selectionStart : page.field.selectionEnd
        const part = document.next(from, backwards)
        if (part.length > 0) {
            page.center(part.from, part.from + part.length)
        }
    }
    function replaceAll() {
        const place = page.field.cursorPosition
        const count = document.replaceAll(finder.strip.replacement)
        page.field.cursorPosition = Math.min(place, page.field.length)
        message.say(qsTr("%n replacement(s) made", "", count))
    }
    function write() {
        page.field.forceActiveFocus(Qt.OtherFocusReason)
    }
    function options() {
        const file = document.file
        return [
            { label: qsTr("Fixed width letters"), checked: NotePreferences.fixedWidth, run: () => NotePreferences.fixedWidth = !NotePreferences.fixedWidth },
            { label: qsTr("Wrap the lines"), checked: NotePreferences.wraps, run: () => NotePreferences.wraps = !NotePreferences.wraps },
            { separator: true },
            { label: qsTr("Duplicate"), symbol: "copy", disabled: !isOpen, run: () => duplicate(file) },
            { label: qsTr("Show in its folder"), symbol: "folder", run: () => FileManager.show([file], root) },
            { label: qsTr("Properties"), symbol: "info", run: () => { document.settle(); FileManager.showProperties([file], root) } },
            { separator: true },
            { label: qsTr("Move to the trash"), symbol: "trash", danger: true, run: () => trash(file) }
        ]
    }
    function optionsOf(note) {
        return [
            { label: qsTr("Open in a new window"), symbol: "windows", run: () => { document.settle(); App.openWindow([note.url.toString()]) } },
            { label: qsTr("Show in its folder"), symbol: "folder", run: () => FileManager.show([note.url], root) },
            { label: qsTr("Duplicate"), symbol: "copy", run: () => duplicate(note.url) },
            { separator: true },
            { label: qsTr("Move to the trash"), symbol: "trash", danger: true, run: () => trash(note.url) }
        ]
    }
    // What is wrong and what can be done: { text, actions }.
    function troubleOf(trouble) {
        switch (trouble) {
        case NoteDocument.Conflict:
            return { text: qsTr("Another program changed this document while you were writing."), actions: [
                { label: qsTr("Keep mine"), run: () => document.keepMine() },
                { label: qsTr("Use the other one"), run: () => document.takeTheirs() }] }
        case NoteDocument.Gone:
            return { text: qsTr("This file was erased or taken to another place."), actions: [
                { label: qsTr("Save it again"), run: () => document.saveAgain() },
                { label: qsTr("Close"), run: () => {
                    const file = document.file
                    document.forget()
                    showFirst(file)
                } }] }
        case NoteDocument.Unsaved:
            return { text: qsTr("It could not be saved. %1 What you wrote is kept apart.").arg(document.reason), actions: [
                { label: qsTr("Try again"), run: () => document.saveAgain() },
                { label: qsTr("Save in the documents"), run: () => document.saveAgain(true) }] }
        case NoteDocument.Drafted:
            return { text: qsTr("There is a text of this document that was not saved. %1.").arg(FileTexts.date(document.draftTime, Desktop.hours24)), actions: [
                { label: qsTr("Recover it"), run: () => document.recover() },
                { label: qsTr("Throw it away"), run: () => document.dropDraft() }] }
        case NoteDocument.Foreign:
            return { text: qsTr("This text is written in an older way. To change it, it becomes UTF-8."), actions: [
                { label: qsTr("Allow changes"), run: () => { document.convert(); write() } }] }
        case NoteDocument.ReadOnly:
            return { text: qsTr("You may read this file, but not change it."), actions: [] }
        default:
            return { text: "", actions: [] }
        }
    }

    title: name === "" ? qsTr("Notes") : name
    // Of dados/aplicativos.json.
    preferredSize: Qt.size(780, 540)
    minimumWidth: 380 - 2 * Theme.frameSide
    minimumHeight: 300 - Theme.frameTop - Theme.frameSide
    Component.onCompleted: OpenNotes.add(root)
    Component.onDestruction: OpenNotes.remove(root)
    onRequested: arguments => {
        const wasNew = isNew
        isNew = false
        const wanted = arguments.slice(0, mostWindows)
        if (wasNew) {
            if (wanted.length === 0) {
                waitsForList = true
            } else {
                show(wanted.shift())
            }
        }
        for (const file of wanted) {
            const other = OpenNotes.windowOf(file)
            if (other !== null) {
                App.prefer(other)
            } else {
                App.openWindow([file])
            }
        }
    }
    onClosing: close => {
        if (!document.settle()) {
            close.accepted = false
            question.ask({
                title: qsTr("Close without saving?"), text: qsTr("What you wrote could not be saved: %1").arg(document.reason),
                confirmation: qsTr("Close"), danger: true, run: () => { document.forget(); root.close() }
            })
        }
    }
    onActiveChanged: {
        if (active) {
            document.look()
            documents.look()
        } else {
            document.save()
        }
    }

    NoteList {
        id: documents

        current: document.file
        onListed: {
            if (root.waitsForList) {
                root.showFirst("")
            }
        }
    }
    NoteDocument {
        id: document

        editor: page.field.textDocument
        lineHeight: page.lineHeight
        cursor: page.field.cursorPosition
        wanted: finder.strip?.wanted ?? ""
        onAboutToShow: page.place = Qt.point(page.contentX, page.contentY)
        onShown: (isSame, cursor) => {
            page.field.cursorPosition = cursor
            page.contentX = isSame ? page.place.x : 0
            page.contentY = isSame ? page.place.y : 0
            if (!isSame) {
                root.write()
            }
        }
        onStateChanged: {
            // Where there is something to do.
            if (state === NoteDocument.Refused || state === NoteDocument.Empty && !root.waitsForList) {
                side.takeKeyboard()
            }
        }
    }
    Connections {
        target: FileOperations
        enabled: root.errand !== ""
        function onCreated(file) {
            if (root.errand === "make") {
                root.errand = ""
                root.show(file)
            }
        }
        function onMade(files) {
            if (root.errand === "rename") {
                if (document.follow(files[0])) {
                    root.errand = ""
                }
            } else if (root.errand === "copy") {
                root.errand = ""
                root.show(files[0])
            }
        }
        function onTrashed() {
            if (root.errand === "trash") {
                root.errand = ""
                root.showFirst(document.file)
            }
        }
        function onFailed(reason) {
            root.errand = ""
            bar.reset()
        }
    }
    Connections {
        target: Errands
        enabled: App.front === root
        function onWarned(text) { message.say(text) }
    }
    Connections {
        target: FileManager
        enabled: App.front === root
        function onRefused() { message.say(qsTr("Nothing here shows folders")) }
    }
    Shortcut {
        sequences: [StandardKey.Save]
        enabled: root.isOpen
        onActivated: {
            document.save()
            if (document.settle() && document.saved) {
                message.say(qsTr("Document saved"))
            }
        }
    }
    Shortcut {
        sequences: [StandardKey.Find]
        enabled: root.isOpen
        onActivated: {
            finder.active = true
            finder.strip.begin(page.field.selectedText)
        }
    }
    Shortcut {
        sequences: [StandardKey.New]
        onActivated: root.make()
    }
    Shortcut {
        sequences: [StandardKey.ZoomIn, "Ctrl+="]
        onActivated: NotePreferences.size += 1
    }
    Shortcut {
        sequences: [StandardKey.ZoomOut]
        onActivated: NotePreferences.size -= 1
    }

    NotesSide {
        id: side

        height: parent.height
        width: implicitWidth
        folded: root.isNarrow
        notes: documents
        current: document.file
        onChosen: url => root.show(url)
        onNewWanted: root.make()
        onMenuWanted: (note, item, x, y, byKeyboard) => menu.openAt(x, y, root.optionsOf(note), item, byKeyboard)
    }
    ContentSheet {
        anchors {
            fill: parent
            leftMargin: side.width
            topMargin: Theme.contentLine
            rightMargin: Theme.contentLine
            bottomMargin: Theme.contentLine
        }

        Item {
            anchors.fill: parent
            visible: root.isOpen || document.state === NoteDocument.Loading

            NoteBar {
                id: bar

                width: parent.width
                name: root.name
                status: [NoteDocument.Conflict, NoteDocument.Gone, NoteDocument.Unsaved].includes(document.trouble) ? qsTr("Not saved")
                    : document.saved ? qsTr("Saved") : qsTr("Saving…")
                narrow: root.isNarrow
                medium: root.isMedium
                finding: finder.active
                onRenamed: name => root.rename(name)
                onFinished: root.write()
                onSizeWanted: by => NotePreferences.size += by
                onMenuWanted: button => menu.openUnder(button, root.options())
                onFindWanted: {
                    finder.active = !finder.active
                    if (finder.active) {
                        finder.strip.begin(page.field.selectedText)
                    } else {
                        root.write()
                    }
                }
            }
            TroubleStrip {
                id: trouble

                readonly property var words: root.troubleOf(document.trouble)

                // The files are taking it away because the person asked for it.
                visible: words.text !== "" && root.errand !== "trash"
                y: bar.height
                width: parent.width
                text: words.text
                actions: words.actions
            }
            Loader {
                id: finder

                readonly property FindStrip strip: item as FindStrip

                active: false
                y: trouble.visible ? trouble.y + trouble.height : bar.height
                width: parent.width
                sourceComponent: FindStrip {
                    matches: document.matches
                    narrow: root.isNarrow
                    editable: document.editable
                    onNextWanted: backwards => root.find(backwards)
                    onReplaceWanted: root.replaceAll()
                    onFinished: {
                        finder.active = false
                        root.write()
                    }
                }
            }
            TextArea {
                id: page

                // How far it was scrolled before another program changed the text.
                property point place

                y: finder.active ? finder.y + finder.height : finder.y
                width: parent.width
                height: foot.y - y
                size: NotePreferences.size
                leading: Theme.noteTextLeading
                fixedWidth: NotePreferences.fixedWidth
                wraps: NotePreferences.wraps
                verticalPadding: Theme.noteTextPadding
                sidePadding: Math.max(Theme.noteTextPadding, (width - Theme.noteTextWidth) / 2)
                label: qsTr("Text of the document")
                placeholder: root.isOpen ? qsTr("Start to write…") : ""
                readOnly: !document.editable
            }
            NoteFoot {
                id: foot

                y: parent.height - height
                width: parent.width
                words: document.words
                characters: document.characters
                place: root.name === "" ? "" : Places.path(Places.parentOf(document.file))
                line: document.line
                column: document.column
                narrow: root.isNarrow
            }
        }
        // .empty of design/orla-kit.css, also for a file that does not open.
        Column {
            anchors.centerIn: parent
            width: Math.min(parent.width - 2 * Theme.emptyPadding, Theme.emptyWidth)
            visible: document.state === NoteDocument.Refused || document.state === NoteDocument.Empty && documents.ready && !root.waitsForList
            spacing: Theme.emptyGap

            Label {
                width: parent.width
                text: document.state === NoteDocument.Refused ? qsTr("“%1” does not open here").arg(root.name) : qsTr("No open document")
                size: Theme.f3
                weight: 600
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WrapAtWordBoundaryOrAnywhere
            }
            Label {
                width: parent.width
                text: document.state === NoteDocument.Refused ? document.reason : qsTr("Choose one of the list or begin a new one.")
                color: Theme.ink3
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.Wrap
            }
            Item {
                width: 1
                height: Theme.emptyButtonTop - Theme.emptyGap
            }
            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                primary: true
                text: qsTr("New document")
                onClicked: root.make()
            }
        }
    }
    AppMenu { id: menu }
    AskDialog { id: question }
    AppMessage { id: message }
}
