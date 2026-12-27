pragma ComponentBehavior: Bound
import QtQuick
import Orla
import Orla.Files

// .bar of design/Arquivos.dc.html.
FocusScope {
    id: root

    required property Journey journey
    property var drive
    // Of the window: what leaves with little room.
    property bool narrow: false
    property bool medium: false
    // For a choice, which has no information beside of the files.
    property bool choosing: false
    property alias search: field.text

    signal chosen(url: url)
    signal written(path: string)
    signal folderWanted()
    signal sortingWanted(button: Item)
    // Down from the search: to what was found.
    signal filesWanted()

    function focusSearch() {
        field.forceActiveFocus(Qt.ShortcutFocusReason)
        field.selectAll()
    }
    function write() {
        address.write()
    }
    function stopWriting() {
        address.stop()
    }

    implicitHeight: Theme.toolBarHeight + 1

    component Tool: IconButton {
        anchors.verticalCenter: tools.verticalCenter
        focusPolicy: Qt.StrongFocus
    }

    Item {
        id: tools

        // "flex: 1 1 170px" and "flex: 0 3 176px": the search only gets smaller, and the address takes what is left.
        readonly property real fixed: {
            let sum = 0
            let count = 0
            for (const one of [back, forward, above, folder, sorting, view, info]) {
                if (one.visible) {
                    sum += one.implicitWidth
                    ++count
                }
            }
            return sum + (count + 1) * Theme.toolBarGap
        }
        readonly property real room: width - fixed
        readonly property real missing: Math.max(0, Theme.addressWidth + Theme.findWidth - room)
        // Each one gives by its size and its factor.
        readonly property real findShare: 3 * Theme.findWidth / (3 * Theme.findWidth + Theme.addressWidth)
        readonly property real findRoom: {
            const wanted = Math.max(Theme.findLeastWidth, Theme.findWidth - missing * findShare)
            // What the address cannot give.
            return Math.max(Theme.findLeastWidth, Math.min(wanted, room - Theme.addressLeastWidth))
        }

        x: Theme.toolBarPadding
        width: parent.width - 2 * x
        height: Theme.toolBarHeight

        Tool {
            id: back

            symbol: "left"
            text: qsTr("Back")
            enabled: root.journey.canBack
            onClicked: root.journey.move(-1)
        }
        Tool {
            id: forward

            visible: !root.narrow
            x: back.x + back.width + Theme.toolBarGap
            symbol: "right"
            text: qsTr("Forward")
            enabled: root.journey.canForward
            onClicked: root.journey.move(1)
        }
        Tool {
            id: above

            visible: !root.narrow
            x: forward.x + forward.width + Theme.toolBarGap
            symbol: "arrowUp"
            text: qsTr("Folder above")
            enabled: root.journey.canUp
            onClicked: root.journey.up()
        }
        AddressBar {
            id: address

            x: (above.visible ? above.x + above.width : back.x + back.width) + Theme.toolBarGap
            anchors.verticalCenter: parent.verticalCenter
            width: field.x - Theme.toolBarGap - x
            folder: root.journey.folder
            drive: root.drive
            takesFiles: !root.choosing
            onChosen: url => root.chosen(url)
            onWritten: path => root.written(path)
        }
        SearchField {
            id: field

            x: (folder.visible ? folder.x : view.x) - Theme.toolBarGap - width
            anchors.verticalCenter: parent.verticalCenter
            width: Math.round(tools.findRoom)
            placeholder: qsTr("Search")
            label: qsTr("Search the files")
            Keys.onDownPressed: root.filesWanted()
            onAccepted: root.filesWanted()
        }
        Tool {
            id: folder

            visible: !root.narrow
            x: sorting.x - Theme.toolBarGap - width
            symbol: "newFolder"
            text: qsTr("New folder")
            enabled: !Places.isInTrash(root.journey.folder)
            onClicked: root.folderWanted()
        }
        Tool {
            id: sorting

            visible: !root.narrow
            x: view.x - Theme.toolBarGap - width
            symbol: "sort"
            text: qsTr("Sort")
            onClicked: root.sortingWanted(sorting)
        }
        SegmentedControl {
            id: view

            x: (info.visible ? info.x - Theme.toolBarGap : parent.width) - width
            anchors.verticalCenter: parent.verticalCenter
            label: qsTr("View")
            options: [qsTr("Grid"), qsTr("List")]
            symbols: ["grid", "list"]
            onActivated: index => FilePreferences.view = index === 0 ? "grid" : "list"

            Binding { view.currentIndex: FilePreferences.view === "grid" ? 0 : 1 }
        }
        Tool {
            id: info

            visible: !root.medium && !root.choosing
            x: parent.width - width
            symbol: "info"
            text: qsTr("Information")
            checkable: true
            Binding { info.checked: FilePreferences.info }
            onClicked: FilePreferences.info = !FilePreferences.info
        }
    }
    Rectangle {
        y: Theme.toolBarHeight
        width: parent.width
        height: 1
        color: Theme.line
    }
}
