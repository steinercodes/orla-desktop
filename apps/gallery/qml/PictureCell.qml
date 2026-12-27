import QtQuick
import QtQuick.Templates as T
import Orla
import Orla.Files

// .shot of design/Galeria.dc.html: a picture of the grid, with its name over it.
T.AbstractButton {
    id: root

    required property fileEntry entry
    property bool favorite: false
    // The keyboard is on it.
    property bool marked: false
    property bool byKeyboard: false

    // The place is one of the window.
    signal menuWanted(x: real, y: real, byKeyboard: bool)

    text: Albums.nameOf(entry)
    hoverEnabled: true
    // The grid has the keyboard.
    focusPolicy: Qt.NoFocus
    // The place in the grid has the keyboard, and so it is what an assistive program reads.
    Accessible.ignored: true

    contentItem: Item {
        SmallPicture {
            anchors.fill: parent
            entry: root.entry
            radius: Theme.shotRadius
            pictureScale: root.hovered && Theme.motionEnabled ? Theme.shotHoverScale : 1
        }
        Rectangle {
            anchors.fill: parent
            anchors.margins: -1
            radius: Theme.shotRadius + 1
            color: "transparent"
            border.width: 1
            border.color: Theme.line
        }
        Rectangle {
            x: Theme.shotNameMargin
            y: parent.height - height - Theme.shotNameMargin
            width: words.x + words.width + Theme.shotNamePadding
            height: Math.round(words.exactHeight + 2 * Theme.shotNameVerticalPadding)
            radius: Theme.shotNameRadius
            color: Theme.shotNameGround

            Label {
                id: words

                x: Theme.shotNamePadding
                y: Theme.shotNameVerticalPadding
                width: Math.min(implicitWidth, root.width - 2 * (Theme.shotNameMargin + Theme.shotNamePadding))
                text: root.text
                size: Theme.f1
                weight: 550
                color: "#ffffff"
                elide: Text.ElideRight
                Accessible.ignored: true
            }
        }
        Rectangle {
            visible: root.favorite
            x: parent.width - width - Theme.shotNameMargin
            y: Theme.shotNameMargin
            width: Theme.shotStarSize
            height: width
            radius: width / 2
            color: Theme.shotNameGround

            Icon {
                anchors.centerIn: parent
                name: "star"
                iconSize: Theme.smallIconSize
                iconColor: Theme.starColor
                filled: true
            }
        }
        FocusRing {
            byKeyboard: root.marked && root.byKeyboard
            focused: root.marked
            controlRadius: Theme.shotRadius
        }
    }

    TapHandler {
        acceptedButtons: Qt.RightButton
        onTapped: point => {
            const place = root.mapToItem(null, point.position)
            root.menuWanted(place.x, place.y, false)
        }
    }
    TapHandler {
        acceptedDevices: PointerDevice.TouchScreen
        onLongPressed: {
            const place = root.mapToItem(null, point.position)
            root.menuWanted(place.x, place.y, false)
        }
    }
}
