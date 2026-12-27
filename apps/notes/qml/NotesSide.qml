pragma ComponentBehavior: Bound
import QtQuick
import Orla
import Orla.Files

// The side of design/Notas.dc.html: the search, a new document, and all of them. With little room, only their symbols.
FocusScope {
    id: root

    required property bool folded
    required property NoteList notes
    required property url current

    readonly property int padding: folded ? Theme.narrowSidePadding : Theme.sidePadding
    // The design counts from the edge of the window, and the frame has a part of it.
    readonly property int leftPadding: padding - Theme.frameSide
    readonly property int itemWidth: width - leftPadding - padding

    signal chosen(url: url)
    signal newWanted()
    // For the document and the item with it. The place is one of the window.
    signal menuWanted(note: var, item: Item, x: real, y: real, byKeyboard: bool)
    function clearSearch() {
        field.clear()
        notes.wanted = ""
    }
    // From the search, or when there is no text.
    function takeKeyboard() {
        const row = Math.max(0, notes.rowOf(current))
        list.positionViewAtIndex(row, ListView.Contain)
        const item = list.itemAtIndex(row) ?? adding
        item.forceActiveFocus(Qt.TabFocusReason)
    }

    implicitWidth: (folded ? Theme.narrowSideWidth : Theme.notesSideWidth) - Theme.frameSide

    SearchField {
        id: field

        visible: !root.folded
        x: root.leftPadding
        y: Theme.contentLine + Theme.sideTopPadding
        width: root.itemWidth - Theme.notesFindGap - adding.width
        overFrame: true
        label: qsTr("Search for documents")
        placeholder: qsTr("Search")
        onEdited: root.notes.wanted = text
        Keys.onDownPressed: root.takeKeyboard()
    }
    IconButton {
        id: adding

        x: root.folded ? root.leftPadding : root.leftPadding + root.itemWidth - width
        y: field.y + (root.folded ? 0 : Math.round((field.fieldHeight - height) / 2))
        focusPolicy: Qt.StrongFocus
        symbol: "plus"
        text: qsTr("New document")
        onClicked: root.newWanted()
    }
    // The sign of the keyboard is a little wider than its item.
    Item {
        id: room

        y: field.y + (root.folded ? adding.height : field.fieldHeight) + Theme.notesFindBottom + Theme.sideSpacing
        width: root.width
        height: root.height - y - (Theme.sideBottomPadding - Theme.frameSide)
        clip: true

        ListView {
            id: list

            function step(by) {
                const next = currentIndex + by
                if (next >= 0 && next < count) {
                    positionViewAtIndex(next, ListView.Contain)
                    itemAtIndex(next)?.forceActiveFocus(Qt.TabFocusReason)
                }
            }

            x: root.leftPadding
            width: root.itemWidth
            height: parent.height
            model: root.notes.rows
            spacing: Theme.sideSpacing
            boundsBehavior: Flickable.StopAtBounds
            acceptedButtons: Qt.NoButton
            // The current one is where the keyboard is.
            highlightFollowsCurrentItem: false
            Accessible.role: Accessible.List
            Accessible.name: qsTr("Documents")

            delegate: NoteItem {
                id: item

                required property noteEntry entry
                required property int index

                width: list.width
                title: entry.title
                detail: entry.detail === "" ? qsTr("Empty") : entry.detail
                iconOnly: root.folded
                checked: Places.same(entry.url, root.current)
                // One stop for the Tab key: the open one, or the first.
                activeFocusOnTab: activeFocus || checked || index === 0 && root.notes.rowOf(root.current) < 0
                onActiveFocusChanged: {
                    if (activeFocus) {
                        list.currentIndex = index
                    }
                }
                onClicked: root.chosen(entry.url)
                onMenuWanted: (x, y, byKeyboard) => {
                    const place = mapToItem(null, x, y)
                    root.menuWanted(entry, item, place.x, place.y, byKeyboard)
                }
                Keys.onUpPressed: list.step(-1)
                Keys.onDownPressed: list.step(1)
            }
        }
    }
    Label {
        visible: root.notes.ready && root.notes.count === 0 && !root.folded
        x: root.leftPadding + Theme.sideItemPadding
        y: room.y + Theme.sideItemPadding
        width: root.itemWidth - 2 * Theme.sideItemPadding
        text: qsTr("No documents")
        color: Theme.frameInk3
        wrapMode: Text.Wrap
    }
    ScrollBar {
        x: parent.width - width
        y: room.y
        height: room.height
        orientation: Qt.Vertical
        size: list.visibleArea.heightRatio
        position: list.visibleArea.yPosition
        near: hover.hovered
        onPositionChanged: {
            if (pressed) {
                list.contentY = position * list.contentHeight
            }
        }
    }
    HoverHandler { id: hover }
}
