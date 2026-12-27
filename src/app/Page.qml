import QtQuick
import Orla

// What a sheet shows, one thing under the other, with the measures of design/Ajustes.dc.html.
Flickable {
    id: root

    default property alias content: column.data
    property real topPadding: Theme.pageTopPadding
    property real bottomPadding: Theme.pageBottomPadding
    property real sidePadding: Theme.pageSidePadding
    property real maximumWidth: Theme.pageMaximumWidth
    property alias spacing: column.spacing

    // Until this item is in the middle, as scrollIntoView with "center".
    function center(item) {
        const place = item.mapToItem(contentItem, 0, 0)
        contentY = Math.max(0, Math.min(contentHeight - height, place.y - (height - item.height) / 2))
    }
    // Only as much as it takes to see all of it.
    function reveal(item) {
        // It may have just come, and the page may not have grown yet.
        column.forceLayout()
        const place = item.mapToItem(contentItem, 0, 0)
        const room = Theme.pageTopPadding
        if (place.y - room < contentY) {
            contentY = Math.max(0, place.y - room)
        } else if (place.y + item.height + room > contentY + height) {
            contentY = Math.min(Math.max(0, contentHeight - height), place.y + item.height + room - height)
        }
    }
    function contains(item) {
        for (let one = item; one; one = one.parent) {
            if (one === contentItem) {
                return true
            }
        }
        return false
    }

    contentWidth: width
    contentHeight: column.height + topPadding + bottomPadding
    boundsBehavior: Flickable.StopAtBounds
    flickableDirection: Flickable.VerticalFlick
    // The wheel and fingers move it, and the button of the mouse is for the controls.
    acceptedButtons: Qt.NoButton
    clip: true

    Column {
        id: column

        x: Math.round((root.width - width) / 2)
        y: root.topPadding
        width: Math.min(root.maximumWidth, root.width - 2 * root.sidePadding)
        spacing: Theme.pageSpacing
    }
    ScrollBar {
        id: bar

        parent: root
        x: root.width - width
        height: root.height
        orientation: Qt.Vertical
        near: hover.hovered
        size: root.visibleArea.heightRatio
        position: root.visibleArea.yPosition
        onPositionChanged: {
            if (pressed) {
                root.contentY = position * root.contentHeight
            }
        }
    }
    HoverHandler { id: hover }
    // The keyboard may reach a control that is out of sight.
    Connections {
        target: root.Window.window
        function onActiveFocusItemChanged() {
            const item = root.Window.window?.activeFocusItem
            if (item && root.contains(item)) {
                root.reveal(item)
            }
        }
    }
}
