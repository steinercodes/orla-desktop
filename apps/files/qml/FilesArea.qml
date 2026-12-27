pragma ComponentBehavior: Bound
import QtQuick
import Orla
import Orla.Files

// The files of a list, in a grid or in lines. Only what is seen has an item, and the items are used again while it
// scrolls. What the pointer and the keys do here is of FilesPage.
FocusScope {
    id: root

    required property FileList files
    required property bool grid
    property bool tellsPlace: false
    // What is seen of it, in its own coordinates.
    property real seenTop: 0
    property real seenHeight: 0
    property int hoveredRow: -1
    property int receivingRow: -1
    property url renaming: ""
    property bool byKeyboard: false
    readonly property alias places: layout

    readonly property real room: Theme.fileRowHeight * 2 // Above and below, so that nothing appears late.
    // The first row and the end, which only change together: between them there would be everything for a moment.
    readonly property point seen: layout.version >= 0 ? Qt.point(layout.firstAt(seenTop - room), layout.endAt(seenTop + seenHeight + room)) : Qt.point(0, 0)
    readonly property int first: seen.x
    readonly property int end: seen.y
    property int slots: 0

    signal renamed(file: url, name: string)
    signal renamingEnded()

    function endRenaming() {
        renaming = ""
        renamingEnded()
    }

    implicitHeight: layout.height
    activeFocusOnTab: true
    onSeenChanged: {
        // Each item has the row that leaves the same rest when divided by their number: another one moves them all.
        const needed = seen.y - seen.x
        if (needed > slots) {
            slots = Math.ceil(needed / 24 + 1) * 24
        }
    }
    onActiveFocusChanged: {
        if (activeFocus && files.current < 0) {
            files.moveTo(0)
        }
    }
    Accessible.role: Accessible.List
    Accessible.name: qsTr("Files")

    FileLayout {
        id: layout

        list: root.files
        width: root.width
        grid: root.grid
        font: sample.font
        fontSize: Theme.f1
        nameLine: Theme.f1 * Theme.fileNameLeading
        namePadding: Theme.fileTilePadding
        minimumTile: Theme.fileTileWidth
        gap: Theme.fileTileGap
        tileHeight: Theme.fileTileTop + Theme.filePlaceHeight + Theme.fileTileSpacing + Theme.fileTileBottom
        rowHeight: Theme.fileRowHeight
    }
    Binding {
        // Only while its field is there to be seen.
        readonly property int row: root.renaming.toString() !== "" && layout.version >= 0 ? root.files.rowOf(root.renaming) : -1

        target: root.files
        property: "held"
        value: row >= root.first && row < root.end
    }
    // As Label draws it.
    Text {
        id: sample

        visible: false
        font.family: Theme.fontFamily
        font.pixelSize: Math.round(Theme.f1 * 2)
        font.variableAxes: ({
                wght: 400
            })
        font.hintingPreference: Font.PreferNoHinting
    }
    Repeater {
        model: root.slots

        FileItem {
            id: item

            required property int index
            readonly property int row: root.first + (((index - root.first) % root.slots) + root.slots) % root.slots
            readonly property bool isUsed: row < root.end
            readonly property rect area: isUsed && layout.version >= 0 ? layout.place(row) : Qt.rect(0, 0, 0, 0)
            readonly property bool isCurrent: isUsed && layout.version >= 0 && root.files.current === row

            visible: isUsed
            focus: isCurrent
            x: area.x
            y: area.y
            width: area.width
            height: area.height
            z: renaming ? 1 : 0
            grid: root.grid
            tellsPlace: root.tellsPlace
            entry: layout.version >= 0 ? root.files.entry(isUsed ? row : -1) : root.files.entry(-1)
            selected: isUsed && layout.version >= 0 && root.files.isSelected(row)
            items: isUsed && !root.grid && entry.folder && layout.version >= 0 ? root.files.itemsIn(row) : -1
            leaving: isUsed && FileClipboard.cut && FileClipboard.files.length > 0 && FileClipboard.leaves(entry.url)
            hovered: isUsed && root.hoveredRow === row
            receives: isUsed && root.receivingRow === row
            renaming: isUsed && Places.same(root.renaming, entry.url)
            byKeyboard: root.byKeyboard
            onRenamed: name => {
                const file = entry.url
                root.endRenaming()
                root.renamed(file, name)
            }
            onGivenUp: root.endRenaming()
        }
    }
}
