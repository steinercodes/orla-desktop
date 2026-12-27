import QtQuick
import Orla

// The content of a section, with the measures of the pages of design/Ajustes.dc.html.
Flickable {
    id: root

    property string title: ""
    property string note: ""
    default property alias content: column.data
    readonly property alias contentColumnWidth: column.width

    // Shows the item that receives the keyboard, also when it is outside of the visible part.
    function reveal(item) {
        for (let parent = item; parent; parent = parent.parent) {
            if (parent === column) {
                const top = item.mapToItem(contentItem, 0, 0).y
                const lowest = Math.max(0, contentHeight - height)
                contentY = Math.max(0, Math.min(contentY, top - column.y, lowest))
                contentY = Math.min(lowest, Math.max(contentY, top + item.height + column.y - height))
                return
            }
        }
    }

    contentWidth: width
    contentHeight: column.height + 26 + 34
    boundsBehavior: Flickable.StopAtBounds
    clip: true

    Connections {
        target: root.Window.window
        function onActiveFocusItemChanged() {
            root.reveal(root.Window.activeFocusItem)
        }
    }

    Column {
        id: column

        x: (root.width - width) / 2
        y: 26
        width: Math.min(700, root.width - 2 * 30)
        spacing: 14

        Column {
            width: parent.width
            spacing: 5

            Label {
                width: parent.width
                text: root.title
                size: Theme.f5
                weight: 700
                letterSpacing: -.025
                leading: 1.2
                elide: Text.ElideRight
                Accessible.role: Accessible.Heading
            }
            Label {
                width: parent.width
                text: root.note
                color: Theme.ink2
                wrapMode: Text.Wrap
            }
        }
    }
}
