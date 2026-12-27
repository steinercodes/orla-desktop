import QtQuick
import QtQuick.Templates as T
import Orla
import Orla.Files

// A folder of the start: button.tile in design/Arquivos.dc.html.
T.AbstractButton {
    id: root

    required property place folder
    property int items: -1

    signal menuWanted(x: real, y: real, byKeyboard: bool)

    // The lines of the prototype, which are not of whole pixels: over some rows that is seen.
    implicitHeight: Math.max(Theme.roundSize, Theme.pageLeading * (Theme.f2 + Theme.f0)) + 2 * Theme.placeCardPadding
    hoverEnabled: true
    focusPolicy: Qt.StrongFocus
    text: folder.name
    Accessible.name: text
    Accessible.description: note.text
    Keys.onReturnPressed: event => { if (!event.isAutoRepeat) click() }
    Keys.onEnterPressed: event => { if (!event.isAutoRepeat) click() }
    Keys.onMenuPressed: menuWanted(Theme.placeCardPadding, height, true)

    background: Rectangle {
        radius: Theme.tileRadius
        color: root.hovered || root.down ? Theme.fill2 : Theme.fill

        Behavior on color {
            enabled: Theme.motionEnabled
            ColorTransition {}
        }
        FocusRing {
            byKeyboard: root.visualFocus
            focused: root.activeFocus
            controlRadius: Theme.tileRadius
        }
    }
    contentItem: Item {
        FolderDrop {
            folder: root.folder.url
            radius: Theme.tileRadius
        }
        Rectangle {
            id: round

            x: Theme.placeCardPadding
            anchors.verticalCenter: parent.verticalCenter
            width: Theme.roundSize
            height: width
            radius: width / 2
            color: Theme.selection

            Icon {
                anchors.centerIn: parent
                name: root.folder.symbol
                iconSize: Theme.iconSize
                iconColor: Theme.accent
            }
        }
        Column {
            id: words

            x: round.x + round.width + Theme.placeCardSpacing
            anchors.verticalCenter: parent.verticalCenter
            width: parent.width - x - Theme.placeCardPadding

            Label {
                width: parent.width
                text: root.folder.name
                weight: 600
                elide: Text.ElideRight
                Accessible.ignored: true
            }
            Label {
                id: note

                width: parent.width
                text: root.items >= 0 ? FileTexts.items(root.items) : ""
                size: Theme.f0
                color: Theme.ink2
                elide: Text.ElideRight
                Accessible.ignored: true
            }
        }
    }
    TapHandler {
        acceptedButtons: Qt.RightButton
        onTapped: point => root.menuWanted(point.position.x, point.position.y, false)
    }
}
