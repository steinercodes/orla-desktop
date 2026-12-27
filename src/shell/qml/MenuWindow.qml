import QtQuick
import Orla

// The window of every menu of the shell.
OverlayWindow {
    id: root

    // Which menu of its surface this is. Empty while it is closed.
    property string kind: ""
    property var items: []

    // "place" is where the menu goes on the monitor: { x, y, up, passage }. With the keyboard on "item" the first line
    // of the menu is marked.
    function openAt(surface, place, lines, name, item) {
        close()
        if (lines.length === 0) {
            return
        }
        items = lines
        const margin = Theme.screenMargin
        const screen = surface.Screen
        content.maximumHeight = screen.height - 2 * margin
        content.layOut()
        const high = content.implicitHeight
        const above = Math.max(margin, place.y - high)
        content.x = Math.round(Math.max(margin, Math.min(place.x, screen.width - content.implicitWidth - margin)))
        content.y = Math.round(place.up ? above
            : place.y + high <= screen.height - margin ? Math.max(margin, place.y)
            : place.y - high > 40 ? place.y - high : Math.max(margin, screen.height - high - margin))
        kind = name
        appear(surface, place.passage)
        if (item?.visualFocus) {
            content.moveTo(false)
        } else {
            content.clearMark()
        }
    }

    title: qsTr("Menu")
    panel: content
    radius: Theme.menuRadius
    onLeft: kind = ""

    MenuContent {
        id: content

        width: implicitWidth
        height: implicitHeight
        focus: true
        items: root.items
        transformOrigin: Item.Top
        onChosen: item => root.choose(() => item.run?.())
        Keys.onEscapePressed: root.close()
    }
}
