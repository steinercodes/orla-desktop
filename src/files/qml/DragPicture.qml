import QtQuick
import Orla
import Orla.Files

// What follows the pointer while files are dragged: data-ghost of design/Main.dc.html. It is drawn once, away from what a
// person sees, and the compositor moves its picture.
Item {
    id: root

    property var entries: []

    function take(files) {
        entries = files
        const scale = Screen.devicePixelRatio
        // Qt lets nothing go on the item that the files were taken from, nor on what is inside of it.
        const from = root
        const urls = files.map(one => one.url)
        const offset = Qt.point(Theme.dragOffset, Theme.dragTopOffset)
        visible = true
        const isBegun = card.grabToImage(result => {
            root.visible = false
            FileDrag.start(from, urls, result.image, scale, offset)
        }, Qt.size(Math.ceil(card.width * scale), Math.ceil(card.height * scale)))
        if (!isBegun) {
            visible = false
        }
    }

    x: -card.width - 100
    y: -card.height - 100
    visible: false

    Rectangle {
        id: card

        width: name.x + name.width + Theme.dragEnd
        height: Theme.dragIconSize + 2 * Theme.dragVerticalPadding
        radius: Theme.dragRadius
        // Nothing blurs what is behind it.
        color: Qt.tint(Theme.sheet, Theme.denserFrame(Theme.menuDensity))
        border.width: 1
        border.color: Theme.highContrast ? Theme.controlLine : Theme.line2

        FilePicture {
            id: picture

            x: Theme.dragStart + Math.round((Theme.dragIconSize - width) / 2)
            anchors.verticalCenter: parent.verticalCenter
            width: implicitWidth
            height: implicitHeight
            entry: root.entries[0] ?? Places.entryOf("")
            iconSize: Theme.dragIconSize
        }
        Label {
            id: name

            x: Theme.dragStart + Theme.dragIconSize + Theme.dragGap
            width: Math.min(Math.ceil(implicitWidth), Theme.dragNameWidth)
            height: parent.height
            text: root.entries.length > 1 ? FileTexts.items(root.entries.length) : root.entries[0]?.name ?? ""
            weight: 550
            elide: Text.ElideRight
        }
    }
}
