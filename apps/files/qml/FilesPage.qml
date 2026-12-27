pragma ComponentBehavior: Bound
import QtQuick
import Orla
import Orla.Files

// The inside of a folder, of the trash, of a search or of the start: .area of design/Arquivos.dc.html. It has the pointer
// and the keyboard of the files. What is done with them is of the window.
FocusScope {
    id: root

    // The files of the folder, or those that were found.
    required property FileList files
    // The last changes, only at the start.
    required property FileList recent
    required property bool home
    required property bool inTrash
    // The one where the things that are let go here stay. Empty when there is none.
    required property url target
    property bool searching: false
    // Those of FileHandling.
    property bool choosing: false
    property bool several: true
    property bool withRecent: true
    // What to say without any file: a title and what to do.
    property string emptyTitle: ""
    property string emptyText: ""

    readonly property bool showsRecent: home && withRecent && FilePreferences.recents && recent.count > 0
    readonly property bool grid: FilePreferences.view === "grid"
    readonly property var areas: showsRecent ? [recentArea, area] : [area]
    readonly property alias selection: hands.selection
    readonly property alias isRenaming: hands.isRenaming
    property alias scrolled: view.contentY

    signal opened(entries: var)
    signal renamed(file: url, name: string)
    signal moved(place: url)
    // Where the pointer is, in the window. Without entries, it is for the folder itself.
    signal menuWanted(entries: var, x: real, y: real, byKeyboard: bool)
    signal placeMenuWanted(place: var, x: real, y: real, byKeyboard: bool)
    signal navigated(step: int)

    function clearSelection() {
        hands.clearSelection()
    }
    // Of the part with the keyboard. The start has two of them, and one may be out of sight: nobody deletes what they do
    // not see.
    function selectAll() {
        if (!several) {
            return
        }
        const where = hands.currentArea()
        areas.filter(one => one !== where).forEach(one => one.files.clearSelection())
        where.files.selectAll()
        const top = where.mapToItem(view, 0, 0).y
        if (top >= view.height || top + where.height <= 0) {
            reveal(where, 0)
        }
    }
    function stopRenaming() {
        hands.stopRenaming()
    }
    function select(where, row, way) {
        hands.select(where, row, way)
    }
    function currentArea() {
        return hands.currentArea()
    }
    function focusFiles(byKeyboard) {
        hands.focusFiles(byKeyboard)
    }
    function rename(url) {
        hands.rename(url)
    }
    // Whether the key was of the files.
    function press(event) {
        return hands.press(event)
    }
    function reveal(where, row) {
        const place = where.places.place(row)
        const start = where.mapToItem(sheet, 0, place.y).y
        // All of the page when it is of the first line, with what is above.
        const above = place.y === 0 && where === areas[0] && !home ? 0 : start - Theme.filesPadding
        view.contentY = Math.max(0, Math.min(Math.max(0, view.contentHeight - view.height),
            Math.max(start + place.height + Theme.filesPadding - view.height, Math.min(above, view.contentY))))
    }
    // Something that has just arrived.
    function show(row) {
        reveal(area, row)
        if (!isRenaming) {
            area.byKeyboard = false
            area.forceActiveFocus(Qt.OtherFocusReason)
        }
    }

    Flickable {
        id: view

        anchors.fill: parent
        contentHeight: Math.max(height, content.y + content.height + Theme.filesPadding)
        boundsBehavior: Flickable.StopAtBounds
        acceptedButtons: Qt.NoButton
        clip: true

        Item {
            id: sheet

            width: view.width
            height: view.contentHeight

            FileHandling {
                id: hands

                anchors.fill: parent
                areas: root.areas
                ghost: dragged
                choosing: root.choosing
                several: root.several
                seenTop: view.contentY
                seenHeight: view.height
                corner: Qt.point(Theme.filesPadding, Theme.filesPadding)
                onOpened: entries => root.opened(entries)
                onMenuWanted: (entries, x, y, byKeyboard) => root.menuWanted(entries, x, y, byKeyboard)
                onReached: (where, row) => root.reveal(where, row)
            }
            Item {
                id: content

                x: Theme.filesPadding
                y: Theme.filesPadding
                width: parent.width - 2 * x
                height: area.visible ? area.y + area.height : beginning.visible ? beginning.height : 0

                Column {
                    id: beginning

                    width: parent.width
                    visible: root.home

                    Item {
                        id: cards

                        readonly property int columns: Math.max(1, Math.floor((width + Theme.placeCardGap) / (Theme.placeCardWidth + Theme.placeCardGap)))
                        readonly property real cell: Math.floor((width - (columns - 1) * Theme.placeCardGap) / columns)

                        width: parent.width
                        height: childrenRect.height

                        Repeater {
                            // Not the start itself, nor the trash.
                            model: root.home ? Places.all.filter(one => one.id !== "home" && one.id !== "trash") : []

                            PlaceCard {
                                id: card

                                required property place modelData
                                required property int index

                                x: index % cards.columns * (cards.cell + Theme.placeCardGap)
                                y: Math.round(Math.floor(index / cards.columns) * (implicitHeight + Theme.placeCardGap))
                                width: cards.cell
                                height: Math.round(implicitHeight)
                                folder: modelData
                                items: folderCount.count
                                onClicked: root.moved(folder.url)
                                onMenuWanted: (x, y, byKeyboard) => {
                                    const place = mapToItem(null, x, y)
                                    root.placeMenuWanted(folder, place.x, place.y, byKeyboard)
                                }

                                FolderModel {
                                    id: folderCount

                                    folder: card.modelData.url
                                }
                            }
                        }
                    }
                    Caption {
                        visible: root.showsRecent
                        text: qsTr("Recently modified")
                    }
                    FilesArea {
                        id: recentArea

                        width: parent.width
                        height: implicitHeight
                        visible: root.showsRecent
                        files: root.recent
                        grid: false
                        tellsPlace: true
                        seenTop: 0
                        seenHeight: height
                        onRenamed: (file, name) => root.renamed(file, name)
                        onRenamingEnded: root.focusFiles(false)
                    }
                    Caption {
                        visible: root.files.count > 0
                        text: qsTr("In the personal folder")
                    }
                }
                FilesHead {
                    id: head

                    visible: !root.home && !root.grid && root.files.count > 0
                    width: parent.width
                    tellsPlace: root.searching
                }
                FilesArea {
                    id: area

                    y: head.visible ? head.height : beginning.visible ? beginning.height : 0
                    width: parent.width
                    height: implicitHeight
                    visible: root.files.count > 0
                    files: root.files
                    grid: root.grid
                    tellsPlace: root.searching
                    seenTop: view.contentY - content.y - y
                    seenHeight: view.height
                    onRenamed: (file, name) => root.renamed(file, name)
                    onRenamingEnded: root.focusFiles(false)
                }
            }
            Marquee {
                visible: hands.marks
                x: hands.marked.x
                y: hands.marked.y
                width: hands.marked.width
                height: hands.marked.height
            }
        }
    }
    component Caption: Item {
        property alias text: words.text

        width: parent?.width ?? 0
        height: Theme.filesCaptionTop + words.height + Theme.filesCaptionBottom

        Label {
            id: words

            x: Theme.filesCaptionInset
            y: Theme.filesCaptionTop
            width: parent.width - 2 * x
            size: Theme.f0
            weight: 600
            color: Theme.ink3
            elide: Text.ElideRight
            Accessible.role: Accessible.Heading
        }
    }

    Column {
        id: nothing

        anchors.horizontalCenter: parent.horizontalCenter
        y: Theme.filesPadding + Math.round((Theme.emptyHeight - height) / 2)
        width: Math.min(parent.width - 2 * Theme.emptyPadding, Theme.emptyWidth)
        visible: !root.home && root.files.count === 0 && !root.files.loading && root.emptyTitle !== ""
        spacing: Theme.emptyGap

        Label {
            width: parent.width
            text: root.emptyTitle
            size: Theme.f3
            weight: 600
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WrapAtWordBoundaryOrAnywhere
        }
        Label {
            width: parent.width
            text: root.emptyText
            color: Theme.ink3
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
        }
    }
    // A folder of this computer is there before anybody sees that it was not.
    Spinner {
        anchors.centerIn: parent
        visible: root.files.loading && root.files.count === 0 && patience.isOver
    }
    Timer {
        id: patience

        property bool isOver: false

        interval: 400
        running: root.files.loading
        onRunningChanged: {
            if (running) {
                isOver = false
            }
        }
        onTriggered: isOver = true
    }
    ScrollBar {
        x: parent.width - width
        height: parent.height
        orientation: Qt.Vertical
        size: view.visibleArea.heightRatio
        position: view.visibleArea.yPosition
        near: over.hovered
        onPositionChanged: {
            if (pressed) {
                view.contentY = position * view.contentHeight
            }
        }
    }
    HoverHandler { id: over }

    FileDropArea {
        id: drop

        // -1 when there is no reason to scroll, or by how much.
        property int pull: 0
        property bool takes: false
        property url folder: ""

        function follow(drag) {
            const hit = hands.at(drag.x, drag.y + view.contentY)
            const entry = hit?.area.files.entry(hit.row)
            const isFolder = entry !== undefined && entry.folder && !entry.broken && !root.inTrash
            let action = isFolder ? FileDrag.actionFor(files, drag.supportedActions, entry.url) : Qt.IgnoreAction
            const into = action !== Qt.IgnoreAction
            if (!into) {
                action = FileDrag.actionFor(files, drag.supportedActions, root.target)
            }
            folder = into ? entry.url : root.target
            for (const one of [recentArea, area]) {
                one.receivingRow = into && hit.area === one ? hit.row : -1
            }
            const does = FileDrag.changes(files, action, folder)
            takes = does && !into
            pull = drag.y > height - Theme.marqueeEdge ? 1 : drag.y < Theme.marqueeEdge ? -1 : 0
            // Back to where they were is not an error, and nothing happens.
            drag.accept(action)
            return does ? action : Qt.IgnoreAction
        }
        function end() {
            takes = false
            pull = 0
            recentArea.receivingRow = -1
            area.receivingRow = -1
        }

        anchors.fill: parent
        enabled: !root.choosing
        onEntered: drag => {
            follow(drag)
            drag.accepted = true
        }
        onPositionChanged: drag => follow(drag)
        onExited: end()
        onDropped: drop => {
            const action = follow(drop)
            end()
            if (action !== Qt.IgnoreAction) {
                Errands.put(files, folder, action)
            }
        }

        Rectangle {
            anchors.fill: parent
            visible: drop.takes
            z: 1
            radius: Theme.dropRadius
            color: "transparent"
            border.width: Theme.dropLine
            border.color: Theme.accent
        }
    }
    // The page follows what is at its edge.
    Timer {
        interval: 16
        repeat: true
        running: drop.pull !== 0 || (hands.marks && (hands.here.y > view.contentY + view.height - Theme.marqueeEdge || hands.here.y < view.contentY + Theme.marqueeEdge))
        onTriggered: {
            const down = drop.pull !== 0 ? drop.pull > 0 : hands.here.y > view.contentY + view.height / 2
            const top = Math.max(0, Math.min(view.contentHeight - view.height, view.contentY + (down ? Theme.marqueeStep : -Theme.marqueeStep)))
            const moved = top - view.contentY
            view.contentY = top
            if (hands.marks) {
                hands.here.y += moved
                hands.mark()
            }
        }
    }
    DragPicture { id: dragged }
}
