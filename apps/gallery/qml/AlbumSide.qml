pragma ComponentBehavior: Bound
import QtQuick
import Orla

// The side of design/Galeria.dc.html. With little room, only the symbols.
FocusScope {
    id: root

    required property bool folded
    required property string album

    readonly property int padding: folded ? Theme.narrowSidePadding : Theme.sidePadding
    // The design counts from the edge of the window, and the frame has a part of it.
    readonly property int leftPadding: padding - Theme.frameSide

    signal chosen(album: string)

    function count(album) {
        return { all: Pictures.all, favorites: Pictures.favorites, wallpapers: Pictures.wallpapers.length, own: Pictures.own }[album]
    }

    implicitWidth: (folded ? Theme.narrowSideWidth : Theme.filesSideWidth) - Theme.frameSide

    Column {
        id: list

        x: root.leftPadding
        y: Theme.contentLine + Theme.sideTopPadding
        width: root.width - x - root.padding
        spacing: Theme.sideSpacing
        Accessible.role: Accessible.List
        Accessible.name: qsTr("Albums")

        Item {
            width: parent.width
            height: Theme.sideCaptionTop + words.height + Theme.sideCaptionBottom
            visible: !root.folded

            Label {
                id: words

                x: Theme.sideCaptionPadding
                y: Theme.sideCaptionTop
                width: parent.width - 2 * x
                text: qsTr("Albums")
                size: Theme.f0
                weight: 600
                color: Theme.frameInk3
                elide: Text.ElideRight
            }
        }
        Repeater {
            id: items

            model: Albums.ids

            SideItem {
                id: item

                required property string modelData
                required property int index

                function step(by) {
                    items.itemAt(index + by)?.forceActiveFocus(Qt.TabFocusReason)
                }

                width: list.width
                focusPolicy: Qt.StrongFocus
                symbol: Albums.symbols[modelData]
                text: Albums.names[modelData]
                count: root.count(modelData)
                iconOnly: root.folded
                checked: root.album === modelData
                // One stop for the Tab key.
                activeFocusOnTab: activeFocus || checked
                onClicked: root.chosen(modelData)
                Keys.onUpPressed: step(-1)
                Keys.onDownPressed: step(1)
            }
        }
    }
}
