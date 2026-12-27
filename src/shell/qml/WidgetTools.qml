import QtQuick
import Orla

// Over a widget of the desktop: the button that takes it away, seen while the pointer is there, and its menu.
Item {
    id: root

    required property Item widget
    // For who hears it, such as "Clock".
    required property string title
    // The button goes a little past the corner.
    readonly property rect corner: Qt.rect(x + button.x, y + button.y, button.width, button.height)

    signal removed()
    signal menuRequested(point: point)

    x: widget.parent.x
    y: widget.parent.y + widget.y
    width: widget.width
    height: widget.height
    visible: widget.visible

    HoverHandler { id: over }
    TapHandler {
        acceptedButtons: Qt.RightButton
        onTapped: eventPoint => root.menuRequested(root.mapToItem(root.parent, eventPoint.position))
    }
    RoundButton {
        id: button

        x: root.width + Theme.roundButtonOffset - width
        y: -Theme.roundButtonOffset
        shown: over.hovered
        focusPolicy: Qt.NoFocus
        text: qsTr("Remove %1 from the desktop").arg(root.title)
        onClicked: root.removed()
    }
}
