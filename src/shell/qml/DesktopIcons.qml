pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Orla
import Orla.Files
import Orla.Settings
import Orla.Shell

// The files of the desktop, over the wallpaper: .desk and .dico of design/Main.dc.html. They are those of a real folder.
FocusScope {
    id: root

    required property screenLayout metrics

    readonly property url folder: Places.folder("desktop")
    readonly property alias files: contents
    readonly property alias places: layout
    readonly property alias selection: hands.selection
    readonly property var measures: Theme.desktopIconSizes[Desktop.iconSize]
    readonly property int cellWidth: measures.cell
    // Without the name, and each line of that.
    readonly property real iconHeight: Theme.desktopIconTop + measures.icon + Theme.desktopIconSpacing + 2 * Theme.desktopNameVerticalPadding + Theme.desktopIconBottom
    readonly property real nameLine: Theme.f1 * Theme.desktopNameLeading
    // With a larger text, two lines of it still end before the next icon.
    readonly property int cellHeight: Math.max(cellWidth + Theme.desktopIconExtraHeight,
        Math.ceil(iconHeight + 2 * nameLine))
    // The new file whose name the person writes next.
    property url fresh: ""

    signal opened(entries: var)
    signal menuWanted(entries: var, x: real, y: real, byKeyboard: bool)
    // They came from another place, or are copies.
    signal putWanted(files: var, folder: url, action: int)
    signal renamed(file: url, name: string)
    signal folderWanted()

    function rename(url) {
        hands.rename(url)
    }
    function awaitName(file) {
        fresh = file
        contents.await([file])
    }
    function selectAll() {
        contents.selectRows(layout.shown)
    }
    // Whether the key was of the files.
    function press(event) {
        return hands.press(event)
    }
    // To where they were let go, when they are of this folder.
    function settle(made) {
        const own = made.filter(file => Places.same(Places.parentOf(file), folder))
        if (own.length > 0) {
            layout.settle(own)
            contents.await(own)
        }
    }

    // As Label draws it.
    Text {
        id: sample

        visible: false
        font.family: Theme.fontFamily
        font.pixelSize: Math.round(Theme.f1 * 2)
        font.weight: Theme.fontHasAxes ? Font.Normal : 550
        font.variableAxes: ({
                wght: 550
            })
        font.hintingPreference: Font.PreferNoHinting
    }
    FolderModel {
        id: contents

        folder: root.folder
        sorting: "name"
        onArrived: row => {
            const url = entry(row).url
            if (Places.same(root.fresh, url)) {
                root.fresh = ""
                root.rename(url)
            }
        }
    }
    IconPlaces {
        id: layout

        list: contents
        columns: Math.max(2, Math.floor((root.width - root.metrics.insetLeft - root.metrics.insetRight - Theme.desktopIconsWidthRoom) / root.cellWidth))
        rows: Math.max(2, Math.floor((root.height - root.metrics.insetTop - root.metrics.insetBottom - Theme.desktopIconsHeightRoom) / root.cellHeight))
        cell: Qt.size(root.cellWidth, root.cellHeight)
        aligned: Desktop.iconsAligned
        gap: Theme.desktopIconGap
        iconHeight: root.iconHeight
        nameLine: root.nameLine
        nameWidth: root.cellWidth - Theme.desktopIconGap - 2 * (Theme.desktopIconPadding + Theme.desktopNamePadding)
        font: sample.font
        fontSize: Theme.f1
    }
    FileHandling {
        id: hands

        anchors.fill: parent
        areas: [area]
        ghost: dragged
        corner: Qt.point(area.x, area.y)
        onOpened: entries => root.opened(entries)
        onMenuWanted: (entries, x, y, byKeyboard) => root.menuWanted(entries, x, y, byKeyboard)
    }
    FocusScope {
        id: area

        // What FileHandling asks of a list.
        readonly property alias files: contents
        readonly property alias places: layout
        property bool byKeyboard: false
        property int hoveredRow: -1
        property int receivingRow: -1
        property url renaming: ""

        x: root.metrics.insetLeft + Theme.desktopIconsLeft
        y: root.metrics.insetTop + Theme.desktopIconsTop
        width: layout.columns * root.cellWidth
        height: layout.rows * root.cellHeight
        focus: true
        activeFocusOnTab: true
        Accessible.role: Accessible.List
        Accessible.name: qsTr("Desktop")
        onActiveFocusChanged: {
            if (activeFocus && contents.current < 0 && layout.shown.length > 0) {
                contents.moveTo(layout.step(-1, Qt.Key_Home, 0))
            }
        }

        Binding {
            target: contents
            property: "held"
            value: area.renaming.toString() !== "" && layout.version >= 0 && layout.place(contents.rowOf(area.renaming)).width > 0
        }
        Repeater {
            model: contents

            // Many files may have no place, and then they have no picture either.
            Loader {
                id: slot

                required property int index
                required property fileEntry entry
                required property bool selected
                required property bool current
                readonly property rect place: layout.version >= 0 ? layout.place(index) : Qt.rect(0, 0, 0, 0)
                readonly property bool renaming: Places.same(area.renaming, entry.url)

                active: place.width > 0
                visible: active
                x: place.x
                y: place.y
                z: renaming ? 1 : 0
                width: place.width
                height: place.height
                focus: current
                sourceComponent: DesktopIcon {
                    entry: slot.entry
                    iconSize: root.measures.icon
                    selected: slot.selected
                    hovered: area.hoveredRow === slot.index
                    receives: area.receivingRow === slot.index
                    leaving: FileClipboard.cut && FileClipboard.files.length > 0 && FileClipboard.leaves(slot.entry.url)
                    renaming: slot.renaming
                    byKeyboard: area.byKeyboard
                    focus: true
                    onRenamed: name => {
                        // This icon may be gone after the first one.
                        const file = slot.entry.url
                        const tell = root.renamed
                        area.endRenaming()
                        tell(file, name)
                    }
                    onGivenUp: area.endRenaming()
                }
            }
        }
        // Those that do not fit are in the folder, and this is the way there.
        T.AbstractButton {
            id: others

            visible: layout.left > 0
            x: layout.rest.x
            y: layout.rest.y
            width: layout.rest.width
            height: layout.rest.height
            focusPolicy: Qt.StrongFocus
            hoverEnabled: true
            text: qsTr("%n more item(s)", "", layout.left)
            Accessible.role: Accessible.Button
            Accessible.name: text
            onClicked: root.folderWanted()
            Keys.onReturnPressed: event => { if (!event.isAutoRepeat) click() }
            Keys.onEnterPressed: event => { if (!event.isAutoRepeat) click() }

            contentItem: DesktopIcon {
                entry: Places.entryOf(root.folder)
                name: others.text
                iconSize: root.measures.icon
                hovered: others.hovered
                Accessible.ignored: true
            }
            background: Item {
                FocusRing {
                    inset: true
                    byKeyboard: others.visualFocus
                    focused: others.activeFocus
                    controlRadius: Theme.desktopIconRadius
                    line: Theme.overviewInk
                }
            }
        }

        function endRenaming() {
            renaming = ""
            byKeyboard = false
            forceActiveFocus(Qt.OtherFocusReason)
        }
    }
    Marquee {
        visible: hands.marks
        x: hands.marked.x
        y: hands.marked.y
        width: hands.marked.width
        height: hands.marked.height
    }
    FileDropArea {
        id: drop

        // They were taken here. When they are let go, the drag has already ended for the one who took them.
        property bool isFromHere: false

        // What letting them go here does: { action, folder, row, moves }. The ones of this folder only go to another place.
        function plan(drag) {
            const hit = hands.at(drag.x, drag.y)
            const entry = hit === null ? undefined : contents.entry(hit.row)
            if (entry !== undefined && entry.folder && !entry.broken) {
                const inside = FileDrag.actionFor(files, drag.supportedActions, entry.url)
                if (inside !== Qt.IgnoreAction) {
                    return { action: inside, folder: entry.url, row: hit.row, moves: false }
                }
            }
            const action = FileDrag.actionFor(files, drag.supportedActions, root.folder)
            return { action: action, folder: root.folder, row: -1, moves: action === Qt.MoveAction && Errands.isIn(files, root.folder) }
        }
        function follow(drag) {
            const what = plan(drag)
            area.receivingRow = what.row
            drag.accept(what.action)
            return what
        }

        anchors.fill: parent
        onEntered: drag => {
            isFromHere = FileDrag.active
            follow(drag)
            drag.accepted = true
        }
        onPositionChanged: drag => follow(drag)
        onExited: area.receivingRow = -1
        onDropped: dropped => {
            const what = follow(dropped)
            area.receivingRow = -1
            const point = Qt.point(dropped.x - area.x, dropped.y - area.y)
            if (what.moves && isFromHere) {
                layout.moveBy(files, Qt.point(dropped.x - hands.grabbed.x, dropped.y - hands.grabbed.y))
            } else if (what.moves) {
                layout.putAt(files, point)
            } else if (what.action !== Qt.IgnoreAction) {
                if (what.row < 0) {
                    layout.expect(files, point)
                }
                root.putWanted(files, what.folder, what.action)
            }
        }
    }
    DragPicture { id: dragged }
}
