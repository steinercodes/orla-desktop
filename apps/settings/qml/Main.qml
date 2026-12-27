pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Orla
import Orla.App
import Orla.Files
import Orla.Services
import Orla.Settings

AppWindow {
    id: root

    property string section: "home"
    readonly property bool isSearching: side.search.trim() !== ""

    function go(name, row, byKeyboard = false, thing = "") {
        const wanted = catalog.named(name)
        if (!wanted) {
            return
        }
        // What had the focus may belong to the page that goes away.
        const moves = name === section && thing !== wanted.thing && (activeFocusItem as T.Control)?.visualFocus
        wanted.thing = thing
        side.search = ""
        if (name !== section) {
            section = name
            wanted.opened()
        }
        const page = pages.itemAt(catalog.all.indexOf(wanted)) as Loader
        page.active = true
        const shown = page.item as SectionPage
        shown.contentY = 0
        if (moves) {
            Qt.callLater(shown.focusFirst)
        }
        if (row) {
            // Once the page has its size.
            Qt.callLater(() => shown.mark(row, byKeyboard))
        }
    }

    title: qsTr("Settings")
    onRequested: arguments => {
        // A page that this version does not have opens the first one, and not an empty window.
        const known = catalog.named(arguments[0] ?? "") !== null
        go(known ? arguments[0] : section, "", false, known ? arguments[1] ?? "" : "")
    }

    Sections { id: catalog }
    Binding {
        target: Moment
        property: "seen"
        value: (root.section === "time" || root.isSearching) && root.visible && root.visibility !== Window.Minimized
    }
    Connections {
        target: Guide
        function onAsked(section, title, thing) { root.go(section, title, false, thing) }
        function onQuestioned(question) { questions.ask(question) }
        function onSaid(text) { message.say(text) }
        function onFileWanted(request, run) { chooser.createObject(root, { transientParent: root, request: request, run: run }) }
    }
    Component {
        id: chooser

        PreferenceChooser {}
    }
    Connections {
        target: PreferenceCopy
        function onSaved(file) { message.say(qsTr("Copy stored: %1, in %2").arg(Places.entryOf(file).name).arg(Places.nameOf(Places.parentOf(file)))) }
        function onBrought(ignored) {
            message.say(ignored === 0 ? qsTr("Preferences brought back") : qsTr("Preferences brought back, except for %n of them", "", ignored))
        }
        function onRestored() { message.say(qsTr("Preferences restored")) }
        function onFailed(reason) { message.say(reason) }
    }
    Connections {
        target: FilePreferences
        function onSaveFailed() { message.say(qsTr("The change could not be saved")) }
    }
    // Of the trash.
    Connections {
        target: Errands
        enabled: App.front === root
        function onSaid(text) { message.say(text) }
        function onWarned(text) { message.say(text) }
    }
    Connections {
        target: Appearance
        function onSaveFailed() { message.say(qsTr("The change could not be saved")) }
    }
    Connections {
        target: Desktop
        function onSaveFailed() { message.say(qsTr("The change could not be saved")) }
    }
    Connections {
        target: Desks
        function onRefused() { message.say(qsTr("The shell of Orla is not answering")) }
    }
    Connections {
        target: GlobalKeys
        function onRefused(reason) { message.say(reason) }
        function onChosen() { message.say(qsTr("Shortcut changed")) }
    }
    Connections {
        target: Programs
        function onFailed(reason) { message.say(reason) }
    }
    Connections {
        target: NoticeTest
        function onFailed() { message.say(qsTr("Nobody receives the notices in this session")) }
    }
    Connections {
        target: Network
        function onJoined(name) { message.say(NetworkNames.joined(name)) }
        function onFailed(name, reason) { message.say(NetworkNames.failure(name, reason)) }
    }
    Connections {
        target: Hotspot
        function onFailed(reason) {
            message.say(reason === "permission" ? NetworkNames.failure("", reason) : qsTr("The access point could not start"))
        }
    }
    Connections {
        target: Bluetooth
        function onJoined(name) {
            Sound.play("link")
            message.say(BluetoothNames.joined(name))
        }
        function onLeft() { Sound.play("unlink") }
        function onFailed(name, reason) { message.say(BluetoothNames.failure(name, reason)) }
    }
    Connections {
        target: Discs
        function onOpened(name, folder) { Programs.openFolder(folder, root) }
        function onEjected(drive, name) { message.say(DiscNames.out(name)) }
        function onAsked() {
            if (Discs.wrong) {
                Discs.giveUp()
                message.say(qsTr("This password did not work. Check it and try again"))
            }
        }
        function onOpenedToRead(name) { message.say(DiscNames.toRead(name)) }
        function onFailed(name, reason, programs) { message.say(DiscNames.failure(name, reason, programs)) }
    }
    Connections {
        target: Accounts
        function onAdded(name) { message.say(qsTr("Account of %1 created").arg(name)) }
        function onFailed(problem) { message.say(AccountNames.problem(problem)) }
    }
    Connections {
        target: ComputerName
        function onRefused() { message.say(qsTr("The name of the computer did not change")) }
    }
    Connections {
        target: PasswordChange
        function onFinished(result) { message.say(AccountNames.passwordResult(result)) }
    }
    Connections {
        target: LoginScreen
        function onFailed() { message.say(qsTr("The login screen did not open")) }
    }
    Shortcut {
        sequences: [StandardKey.Find]
        onActivated: side.focusSearch()
    }

    SideBar {
        id: side

        height: parent.height
        focus: true
        sections: catalog
        current: root.isSearching ? "" : root.section
        folded: root.isNarrow
        onChosen: name => root.go(name, "")
        onSearchAccepted: {
            const first = found.results[0]
            if (first) {
                root.go(first.section, first.row, true)
            }
        }
    }
    ContentSheet {
        id: sheet

        anchors {
            fill: parent
            leftMargin: side.width
            topMargin: Theme.contentLine
            rightMargin: Theme.contentLine
            bottomMargin: Theme.contentLine
        }

        // A page stays once it was seen: Qt 6.12 does not free all the memory of the shadows of one that is destroyed.
        Repeater {
            id: pages

            model: catalog.all

            Loader {
                id: page

                required property Section modelData

                anchors.fill: parent
                active: false
                visible: !root.isSearching && modelData.name === root.section
                sourceComponent: SectionPage {
                    section: page.modelData
                    menu: options
                }
            }
        }
        Loader {
            id: found

            readonly property var results: root.isSearching ? catalog.search(side.search) : []

            anchors.fill: parent
            active: root.isSearching || item !== null
            visible: root.isSearching
            sourceComponent: SearchPage {
                search: side.search.trim()
                results: found.results
                onChosen: (result, byKeyboard) => root.go(result.section, result.row, byKeyboard)
            }
        }
    }
    AppMessage { id: message }
    AppMenu { id: options }
    AskDialog { id: questions }
}
