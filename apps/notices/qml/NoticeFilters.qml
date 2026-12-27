pragma ComponentBehavior: Bound
import QtQuick
import Orla
import Orla.Services

// All of the notices, or those of only one application: the buttons over the list in design/Avisos.dc.html.
Flickable {
    id: root

    function reveal(item) {
        const start = item.mapToItem(contentItem, 0, 0).x
        contentX = Math.max(0, Math.min(Math.max(start + item.width + Theme.noticeFilterInset - width, contentX), start - Theme.noticeFilterInset))
    }

    component FilterButton: Button {
        required property string group

        implicitHeight: Math.max(Theme.noticeFilterHeight, implicitContentHeight)
        width: Math.min(implicitWidth, root.width - 2 * Theme.noticeFilterInset)
        leftPadding: Theme.noticeFilterPadding
        rightPadding: Theme.noticeFilterPadding
        checked: NoticeBook.chosen === group
        Accessible.checkable: true
        // The button writes over it when an assistive program starts.
        Accessible.onCheckableChanged: Accessible.checkable = true
        onClicked: NoticeBook.chosen = group
        onActiveFocusChanged: {
            if (activeFocus) {
                root.reveal(this)
            }
        }

        InnerLine {
            visible: parent.checked
            radius: Theme.buttonRadius
            border.width: Theme.noticeFilterLine
            border.color: Theme.accent
        }
    }

    implicitHeight: buttons.height + Theme.noticeFilterBottom
    contentWidth: buttons.width + 2 * Theme.noticeFilterInset
    interactive: contentWidth > width
    clip: interactive
    boundsBehavior: Flickable.StopAtBounds
    flickableDirection: Flickable.HorizontalFlick
    ScrollBar.horizontal: ScrollBar { near: hover.hovered }
    Accessible.role: Accessible.Grouping
    Accessible.name: qsTr("Applications")

    HoverHandler { id: hover }
    Row {
        id: buttons

        x: Theme.noticeFilterInset
        spacing: Theme.noticeFilterGap

        FilterButton {
            group: ""
            text: qsTr("All")
        }
        Repeater {
            model: NoticeBook.groups

            FilterButton {
                required property noticeGroup entry

                group: entry.id
                text: entry.name
            }
        }
    }
}
