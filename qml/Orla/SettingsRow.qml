import QtQuick

// .row in design/orla-kit.css: a title with a note, and the control of the setting at the end.
Item {
    id: root

    default property alias control: slot.data
    property string title: ""
    property string note: ""
    property string symbol: ""
    // In place of the symbol, such as the icon of an application.
    property alias picture: pictureSlot.data
    // The control goes under the texts when they would have less than this.
    property int textWidth: Theme.rowTextWidth
    // Its texts have the lines of the page, as those of the accent color in design/Ajustes.dc.html.
    property bool loose: false
    // The most that the control can take, which is all of the row when it is under the texts.
    readonly property real controlRoom: width - texts.x

    // Where the control begins when it is under the texts, if there are any.
    readonly property real stackedTop: texts.height > 0 ? texts.height + Theme.rowGap : 0
    // As "flex: 1 1 130px" does in the prototype.
    readonly property bool stacked: slot.width > 0 && width - texts.x - slot.width - Theme.rowGap < textWidth
    property bool last: Positioner.isLastItem

    implicitWidth: texts.x + Math.max(heading.implicitWidth, remark.implicitWidth) + Theme.rowGap + slot.width
    implicitHeight: Math.max(Theme.rowHeight, 2 * Theme.rowPadding + content.height + (last ? 0 : 1))
    anchors.left: parent?.left
    anchors.right: parent?.right

    Item {
        id: content

        y: Math.round((root.height - (root.last ? 0 : 1) - height) / 2)
        width: parent.width
        height: root.stacked ? root.stackedTop + slot.height : Math.max(texts.height, slot.height)

        Icon {
            id: icon

            y: Math.round((texts.height - height) / 2) + texts.y
            visible: root.symbol !== ""
            name: root.symbol
            iconSize: Theme.iconSize
            iconColor: Theme.accent
        }
        Item {
            id: pictureSlot

            y: Math.round((texts.height - height) / 2) + texts.y
            width: childrenRect.width
            height: childrenRect.height
        }
        Column {
            id: texts

            x: icon.visible ? icon.width + Theme.rowGap : pictureSlot.width > 0 ? pictureSlot.width + Theme.rowGap : 0
            y: root.stacked ? 0 : Math.round((parent.height - height) / 2)
            width: parent.width - x - (root.stacked || slot.width === 0 ? 0 : slot.width + Theme.rowGap)

            Label {
                id: heading

                visible: text !== ""
                width: parent.width
                text: root.title
                weight: 550
                leading: root.loose ? Theme.pageLeading : 1.35
                wrapMode: Text.Wrap
            }
            Label {
                id: remark

                width: parent.width
                visible: text !== ""
                text: root.note
                size: Theme.f1
                color: Theme.ink3
                // Both lines are 39.2 pixels high in the design, and here each of them has a whole number.
                leading: root.loose ? Math.floor(Theme.pageLeading * Theme.f2) / Theme.f1 : 1.35
                wrapMode: Text.Wrap
            }
        }
        Item {
            id: slot

            x: root.stacked ? texts.x : Math.round(parent.width - width)
            // On a whole pixel, or the lines of the control would be soft.
            y: root.stacked ? root.stackedTop : Math.floor((parent.height - height) / 2)
            width: childrenRect.width
            height: childrenRect.height
        }
    }
    Rectangle {
        y: root.height - 1
        width: parent.width
        height: 1
        visible: !root.last
        color: Theme.line
    }
}
