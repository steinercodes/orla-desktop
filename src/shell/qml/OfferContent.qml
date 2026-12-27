pragma ComponentBehavior: Bound
import QtQuick
import Orla
import Orla.Shell

// The windows that can fill the space beside one that was just placed: .asst of design/orla-kit.css.
FocusScope {
    id: root

    // Each one is { id, title, entry }.
    required property var windows

    signal chosen(window: string)
    signal dismissed()

    // As in the menus, the keyboard marks a window only once it is used.
    function clearMark() {
        panel.forceActiveFocus()
    }
    function mark(index) {
        (choices.itemAt(index) as LauncherItem)?.forceActiveFocus(Qt.TabFocusReason)
    }

    Accessible.role: Accessible.Dialog
    Accessible.name: title.text
    Keys.onLeftPressed: mark(0)
    Keys.onRightPressed: mark(0)
    Keys.onUpPressed: mark(0)
    Keys.onDownPressed: mark(0)
    Keys.onTabPressed: mark(0)

    Glass {
        id: panel

        anchors.fill: parent
        focus: true
        radius: Theme.windowRadius
    }
    TapHandler {
        onTapped: root.dismissed()
    }
    Flickable {
        id: view

        anchors.fill: parent
        anchors.margins: Theme.offerPadding
        contentHeight: Math.max(height, column.implicitHeight)
        clip: contentHeight > height
        interactive: contentHeight > height

        Column {
            id: column

            anchors.verticalCenter: parent.verticalCenter
            width: parent.width
            spacing: Theme.offerSpacing

            Label {
                id: title

                width: parent.width
                horizontalAlignment: Text.AlignHCenter
                text: qsTr("Fill this space")
                weight: 650
                wrapMode: Text.Wrap
            }
            // Each row is in the middle, also the last one.
            Item {
                id: rows

                readonly property int step: Theme.offerItemWidth + Theme.offerItemGap
                readonly property int columns: Math.max(1, Math.min(choices.count, Math.floor((width + Theme.offerItemGap) / step)))
                readonly property real itemHeight: choices.count > 0 ? (choices.itemAt(0) as LauncherItem).implicitHeight : 0

                width: parent.width
                height: Math.ceil(choices.count / columns) * (itemHeight + Theme.offerItemGap) - Theme.offerItemGap

                Repeater {
                    id: choices

                    model: root.windows

                    LauncherItem {
                        id: item

                        required property int index
                        required property var modelData
                        readonly property int row: Math.floor(index / rows.columns)
                        readonly property int inRow: Math.min(rows.columns, choices.count - row * rows.columns)

                        entry: modelData.entry
                        text: modelData.title
                        width: Theme.offerItemWidth
                        x: Math.round((rows.width - inRow * rows.step + Theme.offerItemGap) / 2) + (index % rows.columns) * rows.step
                        y: row * (rows.itemHeight + Theme.offerItemGap)
                        onClicked: root.chosen(modelData.id)
                        onActiveFocusChanged: {
                            if (activeFocus) {
                                view.contentY = Math.max(0, Math.min(view.contentHeight - view.height,
                                    item.mapToItem(view.contentItem, 0, 0).y - Theme.offerSpacing))
                            }
                        }
                        Keys.onLeftPressed: root.mark(index - 1)
                        Keys.onRightPressed: root.mark(index + 1)
                        Keys.onUpPressed: root.mark(index - rows.columns)
                        Keys.onDownPressed: root.mark(index + rows.columns)
                    }
                }
            }
            Label {
                width: parent.width
                horizontalAlignment: Text.AlignHCenter
                text: qsTr("Click outside or press Esc to leave it empty")
                size: Theme.f1
                color: Theme.ink2
                wrapMode: Text.Wrap
            }
        }
    }
}
