pragma ComponentBehavior: Bound
import QtQuick
import Orla

// The music and the videos of the person, at the left of design/Midia.dc.html. With little room, only the symbols.
FocusScope {
    id: root

    required property bool folded

    readonly property int padding: folded ? Theme.narrowSidePadding : Theme.sidePadding
    // The design counts from the edge of the window, and the frame has a part of it.
    readonly property int leftPadding: padding - Theme.frameSide
    readonly property string current: Player.track.url.toString()

    signal chosen(track: url)
    // The place is one of the window.
    signal menuWanted(track: url, x: real, y: real, byKeyboard: bool)
    signal bringWanted()

    // To the one that is on the stage.
    function show() {
        const row = Library.rowOf(Player.track.url)
        if (row >= 0 && !list.activeFocus) {
            list.currentIndex = row
            list.positionViewAtIndex(row, ListView.Contain)
        }
    }

    implicitWidth: (folded ? Theme.narrowSideWidth : Theme.mediaSideWidth) - Theme.frameSide
    onCurrentChanged: show()

    Connections {
        target: Library
        function onModelReset() { root.show() }
    }
    Item {
        id: room

        y: Theme.contentLine
        width: parent.width
        height: (root.folded ? parent.height - Theme.frameSide : bring.y - Theme.sideSpacing) - y
        // A list does not cut what goes over its border.
        clip: true

        ListView {
            id: list

            readonly property int page: Math.max(1, Math.floor(height / (Theme.trackHeight + spacing)) - 1)

            function go(row) {
                if (count === 0) {
                    return
                }
                currentIndex = Math.max(0, Math.min(count - 1, row))
                // The list gives it the keyboard, and does not tell why.
                const item = currentItem as TrackItem
                item.focusReason = Qt.TabFocusReason
            }

            x: root.leftPadding
            width: parent.width - x - root.padding
            height: parent.height
            model: Library
            spacing: Theme.sideSpacing
            boundsBehavior: Flickable.StopAtBounds
            // Where the keyboard is, and not what plays.
            currentIndex: 0
            highlightMoveDuration: 0
            section.property: "kind"
            section.delegate: TrackCaption {
                required property string section

                width: ListView.view.width
                folded: root.folded
                text: section === "video" ? qsTr("Videos") : qsTr("Music")
            }
            // A part without anything still has its name.
            header: Item {
                width: ListView.view?.width ?? 0
                height: Theme.sideTopPadding + none.height

                TrackCaption {
                    id: none

                    y: Theme.sideTopPadding
                    width: parent.width
                    folded: root.folded || Library.count > Library.videos
                    text: qsTr("Music")
                }
            }
            footer: TrackCaption {
                width: ListView.view?.width ?? 0
                folded: root.folded || Library.videos > 0
                text: qsTr("Videos")
            }
            delegate: TrackItem {
                required property int index

                width: ListView.view.width
                focusPolicy: Qt.StrongFocus
                // One stop for the Tab key.
                activeFocusOnTab: activeFocus || ListView.isCurrentItem
                iconOnly: root.folded
                current: entry.url.toString() === root.current
                playing: Player.playing
                onClicked: root.chosen(entry.url)
                // Whoever clicks twice, as on a file, does not want a pause.
                onDoubleClicked: {}
                onActiveFocusChanged: {
                    if (activeFocus) {
                        list.currentIndex = index
                    }
                }
                onMenuWanted: (x, y, byKeyboard) => root.menuWanted(entry.url, x, y, byKeyboard)
            }
            Accessible.role: Accessible.List
            Accessible.name: qsTr("Library")
            Keys.onUpPressed: go(currentIndex - 1)
            Keys.onDownPressed: go(currentIndex + 1)
            Keys.onPressed: event => {
                const wanted = new Map([[Qt.Key_Home, 0], [Qt.Key_End, count - 1], [Qt.Key_PageUp, currentIndex - page], [Qt.Key_PageDown, currentIndex + page]])
                    .get(event.key)
                if (wanted !== undefined) {
                    go(wanted)
                    event.accepted = true
                }
            }
        }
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
                list.contentY = list.originY + position * list.contentHeight
            }
        }
    }
    HoverHandler {
        id: hover
    }
    Button {
        id: bring

        visible: !root.folded
        x: root.leftPadding
        y: root.height + Theme.frameSide - Theme.sideBottomPadding - height
        width: root.width - x - root.padding
        symbol: "upload"
        text: qsTr("Import audio")
        onClicked: root.bringWanted()
    }
}
