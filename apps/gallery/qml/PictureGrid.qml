pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Orla
import Orla.Files

// The sheet with the pictures of an album: design/Galeria.dc.html.
ContentSheet {
    id: root

    required property PictureList pictures
    required property bool narrow

    signal opened(row: int)
    // For the picture in this row. The place is one of the window.
    signal menuWanted(row: int, x: real, y: real, byKeyboard: bool)
    signal trashWanted(row: int)
    signal bringWanted()
    signal dropped(files: list<url>)

    // To the picture where the keyboard was.
    function takeKeyboard(reason) {
        grid.byKeyboard = reason === Qt.TabFocusReason
        if (pictures.current < 0) {
            pictures.select(0)
        }
        if (pictures.count > 0) {
            grid.forceActiveFocus(reason)
        } else {
            bring.forceActiveFocus(reason)
        }
        show()
    }
    function show() {
        grid.follow()
        grid.reveal(pictures.current)
    }

    Item {
        id: bar

        width: parent.width
        height: Theme.toolBarHeight + 1

        Label {
            x: Theme.toolBarPadding + Theme.galleryTitlePadding
            width: (work.visible ? work.x : sizes.visible ? sizes.x : bring.x) - Theme.toolBarGap - x
            height: Theme.toolBarHeight
            text: Albums.names[root.pictures.album] ?? ""
            size: Theme.f3
            weight: 650
            elide: Text.ElideRight
            Accessible.role: Accessible.Heading
        }
        Label {
            id: work

            readonly property bool isBusy: FileOperations.busy && FileOperations.task === "copy"

            visible: isBusy && !root.narrow
            x: sizes.x - width - Theme.toolBarGap * 2
            height: Theme.toolBarHeight
            text: FileOperations.progress < 0 ? qsTr("Importing…") : qsTr("Importing… %1%").arg(Math.round(FileOperations.progress * 100))
            size: Theme.f1
            color: Theme.ink3
            tabularDigits: true
        }
        Slider {
            id: sizes

            visible: !root.narrow
            x: bring.x - Theme.toolBarGap - width
            y: Math.round((Theme.toolBarHeight - height) / 2)
            width: Theme.gallerySliderWidth
            focusPolicy: Qt.StrongFocus
            label: qsTr("Size of the pictures")
            from: GalleryPreferences.smallest
            to: GalleryPreferences.largest
            stepSize: 1
            value: GalleryPreferences.size
            onMoved: GalleryPreferences.size = value
        }
        Button {
            id: bring

            x: parent.width - Theme.toolBarPadding - width
            y: Math.round((Theme.toolBarHeight - height) / 2)
            focusPolicy: Qt.StrongFocus
            symbol: work.isBusy ? "x" : "upload"
            text: work.isBusy ? qsTr("Stop") : qsTr("Import")
            display: root.narrow ? T.AbstractButton.IconOnly : T.AbstractButton.TextBesideIcon
            onClicked: {
                if (work.isBusy) {
                    FileOperations.cancel()
                } else {
                    root.bringWanted()
                }
            }
        }
        Rectangle {
            y: Theme.toolBarHeight
            width: parent.width
            height: 1
            color: Theme.line
        }
    }
    // As wide as the sheet, because the ring of the first ones goes over the padding.
    Item {
        id: area

        y: bar.height
        width: parent.width
        height: parent.height - y
        clip: true

        GridView {
            id: grid

            readonly property real room: root.width - 2 * Theme.shotPadding
            // "repeat(auto-fill, minmax(SIZE, 1fr))".
            readonly property int columns: Math.max(1, Math.floor((room + Theme.shotGap) / (GalleryPreferences.size + Theme.shotGap)))
            readonly property real pictureWidth: (room - (columns - 1) * Theme.shotGap) / columns
            readonly property real pictureHeight: pictureWidth * Theme.shotShape
            readonly property int rows: Math.max(1, Math.floor(height / cellHeight))
            property bool byKeyboard: false
            property bool isNew: true

            // Without moving what is seen.
            function follow() {
                if (currentIndex !== root.pictures.current) {
                    currentIndex = root.pictures.current
                }
            }
            function reveal(row) {
                if (row < columns) {
                    contentY = originY - topMargin // Its own function would leave the margin out.
                } else {
                    positionViewAtIndex(row, GridView.Contain)
                }
            }
            function go(row) {
                const next = Math.max(0, Math.min(count - 1, row))
                byKeyboard = true
                root.pictures.select(next)
                reveal(next)
            }

            x: Theme.shotPadding
            // The gap after the last column goes over the padding. The part of a pixel is so that it always fits.
            width: columns * cellWidth + .5
            height: parent.height
            cellWidth: pictureWidth + Theme.shotGap
            cellHeight: pictureHeight + Theme.shotGap
            topMargin: Theme.shotPadding
            bottomMargin: Theme.shotPadding - Theme.shotGap
            model: root.pictures
            // Something of what comes next is ready.
            cacheBuffer: Math.round(cellHeight * 2)
            reuseItems: true
            highlightFollowsCurrentItem: false
            keyNavigationEnabled: false
            boundsBehavior: Flickable.StopAtBounds
            acceptedButtons: Qt.NoButton
            activeFocusOnTab: count > 0
            visible: count > 0
            Accessible.role: Accessible.List
            Accessible.name: qsTr("Pictures")
            onActiveFocusChanged: {
                if (activeFocus && root.pictures.current < 0) {
                    root.pictures.select(0)
                }
            }
            // The same picture stays at the top while they change their size.
            onColumnsChanged: Qt.callLater(root.show)
            Keys.onPressed: event => {
                const row = root.pictures.current
                const steps = { [Qt.Key_Left]: -1, [Qt.Key_Right]: 1, [Qt.Key_Up]: -columns, [Qt.Key_Down]: columns, [Qt.Key_PageUp]: -rows * columns,
                    [Qt.Key_PageDown]: rows * columns, [Qt.Key_Home]: -count, [Qt.Key_End]: count }[event.key]
                if (event.modifiers & (Qt.AltModifier | Qt.MetaModifier | Qt.ControlModifier)) {
                    return
                }
                event.accepted = true
                if (steps !== undefined) {
                    // Up from the first line stays in the same column.
                    go(Math.abs(steps) === columns && (row + steps < 0 || (row + steps >= count && Math.floor(row / columns) === Math.floor((count - 1) / columns))) ? row : row + steps)
                } else if (row < 0 || event.isAutoRepeat) {
                    event.accepted = row >= 0
                } else if ([Qt.Key_Return, Qt.Key_Enter, Qt.Key_Space].includes(event.key)) {
                    root.opened(row)
                } else if (event.key === Qt.Key_Delete) {
                    root.trashWanted(row)
                } else if (event.key === Qt.Key_Menu || (event.key === Qt.Key_F10 && event.modifiers & Qt.ShiftModifier)) {
                    const place = currentItem?.mapToItem(null, Theme.shotNameMargin, currentItem.height) ?? mapToItem(null, 0, 0)
                    root.menuWanted(row, place.x, place.y, true)
                } else {
                    event.accepted = false
                }
            }

            delegate: Item {
                id: cell

                required property fileEntry entry
                required property int index

                width: grid.cellWidth
                height: grid.cellHeight
                // One that waits for another picture is not there for assistive programs either.
                GridView.onPooled: visible = false
                GridView.onReused: visible = true
                Accessible.role: Accessible.Button
                Accessible.name: qsTr("Open %1").arg(picture.text)
                Accessible.description: picture.favorite ? qsTr("Favorite") : ""
                Accessible.onPressAction: picture.click()

                PictureCell {
                    id: picture

                    width: grid.pictureWidth
                    height: grid.pictureHeight
                    entry: cell.entry
                    favorite: Pictures.marks >= 0 && Pictures.isFavorite(cell.entry.url)
                    marked: cell.GridView.isCurrentItem && grid.activeFocus
                    byKeyboard: grid.byKeyboard
                    onClicked: {
                        grid.byKeyboard = false
                        root.opened(cell.index)
                    }
                    onMenuWanted: (x, y, byKeyboard) => {
                        grid.byKeyboard = false
                        root.pictures.select(cell.index)
                        root.menuWanted(cell.index, x, y, byKeyboard)
                    }
                }
            }
            Connections {
                target: root.pictures
                function onSelectionChanged() { grid.follow() }
                function onCountChanged() {
                    Qt.callLater(grid.follow)
                    if (grid.count === 0) {
                        grid.isNew = true
                    } else if (grid.isNew) {
                        grid.isNew = false
                        Qt.callLater(root.show)
                    }
                }
                function onSourceChanged() { Qt.callLater(root.show) }
            }
        }
    }
    ScrollBar {
        x: parent.width - width
        y: area.y
        height: area.height
        orientation: Qt.Vertical
        size: grid.visibleArea.heightRatio
        position: grid.visibleArea.yPosition
        near: hover.hovered
        onPositionChanged: {
            if (pressed) {
                grid.contentY = grid.originY - grid.topMargin + position * (grid.contentHeight + grid.topMargin + grid.bottomMargin)
            }
        }
    }
    HoverHandler { id: hover }

    TextColumn {
        id: nothing

        readonly property real exactTop: Theme.galleryEmptyTop + (parent.height - Theme.galleryEmptyTop - exactHeight) / 2

        visible: root.pictures.count === 0 && !root.pictures.loading
        x: Math.round((parent.width - width) / 2)
        y: Math.floor(exactTop)
        offset: exactTop - y
        width: Math.min(parent.width - 2 * Theme.emptyPadding, Theme.emptyWidth)
        height: implicitHeight
        spacing: Theme.emptyGap

        Label {
            width: parent.width
            text: qsTr("No pictures here")
            size: Theme.f3
            weight: 600
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
        }
        Label {
            width: parent.width
            text: root.pictures.album === "favorites" ? qsTr("Open a picture and touch the star.") : qsTr("Use Import to bring pictures from your computer.")
            color: Theme.ink3
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
        }
    }
    FileDropArea {
        id: drop

        // The ones that are already here have nowhere to go.
        readonly property bool takes: containsDrag && files.some(file => !Pictures.isHere(file))

        anchors.fill: parent
        onDropped: event => {
            event.accept(Qt.CopyAction)
            root.dropped(files)
        }
    }
    Rectangle {
        y: area.y
        width: root.width
        height: area.height
        visible: drop.takes
        radius: Theme.dropRadius
        color: "transparent"
        border.width: Theme.dropLine
        border.color: Theme.accent
    }
}
