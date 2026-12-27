pragma ComponentBehavior: Bound
import QtQuick
import Orla
import Orla.Switcher

// The windows in a row, the last used first, with a mark on the next one to use: swi of design/Main.dc.html. A row that
// is wider than the monitor moves to show the marked one.
Glass {
    id: root

    // Each one with a caption and an icon.
    required property var windows
    required property int currentIndex
    required property real widest

    signal chosen(index: int)

    readonly property alias count: items.count
    readonly property int step: Theme.switcherItemWidth + Theme.switcherGap
    readonly property real rowWidth: items.count * step - Theme.switcherGap

    component MarkedRow: Row {
        required property int marked
    }

    implicitWidth: Math.min(widest, rowWidth + 2 * Theme.switcherPadding)
    implicitHeight: row.height + 2 * Theme.switcherPadding
    radius: Theme.switcherRadius
    Accessible.role: Accessible.List
    Accessible.name: qsTr("Switch windows")

    Item {
        id: view

        x: Theme.switcherPadding
        y: Theme.switcherPadding
        width: root.width - 2 * x
        height: row.height
        clip: root.rowWidth > width

        MarkedRow {
            id: row

            marked: root.currentIndex
            x: -Math.max(0, Math.min(root.rowWidth - view.width,
                root.currentIndex * root.step + Theme.switcherItemWidth / 2 - view.width / 2))
            spacing: Theme.switcherGap

            Repeater {
                id: items

                model: root.windows

                Rectangle {
                    id: item

                    required property int index
                    required property string caption
                    required property var icon
                    // Not by the id, which is gone before this item when the switcher closes.
                    readonly property bool marked: index === (parent as MarkedRow)?.marked

                    width: Theme.switcherItemWidth
                    height: name.y + name.implicitHeight + Theme.switcherItemVerticalPadding
                    radius: Theme.switcherItemRadius
                    color: marked ? Theme.fill2 : "transparent"
                    border.width: marked ? Theme.switcherMarkWidth : 0
                    border.color: Theme.accent
                    Accessible.role: Accessible.ListItem
                    Accessible.name: caption
                    Accessible.selected: marked

                    WindowIcon {
                        anchors.horizontalCenter: parent.horizontalCenter
                        y: Theme.switcherItemVerticalPadding
                        width: Theme.switcherIconSize
                        height: Theme.switcherIconSize
                        icon: item.icon
                    }
                    Label {
                        id: name

                        x: Theme.switcherItemPadding
                        y: Theme.switcherItemVerticalPadding + Theme.switcherIconSize + Theme.switcherItemGap
                        width: parent.width - 2 * x
                        horizontalAlignment: Text.AlignHCenter
                        text: item.caption
                        size: Theme.f1
                        weight: 550
                        elide: Text.ElideRight
                        Accessible.ignored: true
                    }
                    MouseArea {
                        anchors.fill: parent
                        onClicked: root.chosen(item.index)
                    }
                }
            }
        }
    }
}
