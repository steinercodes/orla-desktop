pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Orla
import Orla.Files

// The other pictures of the list, under the one that is seen. The arrow keys of the view go through them.
Item {
    id: root

    required property PictureList pictures

    signal chosen(row: int)

    implicitHeight: 1 + Theme.stripHeight + 2 * Theme.stripVerticalPadding
    clip: true

    Rectangle {
        width: parent.width
        height: 1
        color: Theme.stageLine
    }
    ListView {
        id: list

        // The next ones slide. To one far away it goes at once, or all of those between them would be read.
        property bool isFar: true

        function follow() {
            const next = root.pictures.current
            if (count > 0 && currentIndex !== next) {
                isFar = currentIndex < 0 || Math.abs(next - currentIndex) * (Theme.stripWidth + spacing) > width
                currentIndex = next
            }
        }

        y: 1 + Theme.stripVerticalPadding
        width: parent.width
        height: Theme.stripHeight
        orientation: ListView.Horizontal
        leftMargin: Theme.stripPadding
        rightMargin: Theme.stripPadding
        spacing: Theme.stripGap
        // Nothing is read while nobody sees it.
        model: root.visible ? root.pictures : null
        cacheBuffer: 4 * Theme.stripWidth
        reuseItems: true
        boundsBehavior: Flickable.StopAtBounds
        acceptedButtons: Qt.NoButton
        keyNavigationEnabled: false
        // The current one is never at the edge, where nobody sees what comes next.
        highlightRangeMode: ListView.ApplyRange
        preferredHighlightBegin: Math.min(width / 2, 2 * Theme.stripWidth)
        preferredHighlightEnd: Math.max(width / 2, width - 2 * Theme.stripWidth)
        highlightMoveDuration: isFar ? 0 : Theme.stageDuration
        highlightMoveVelocity: -1
        Accessible.role: Accessible.List
        Accessible.name: qsTr("Pictures")
        onModelChanged: {
            currentIndex = -1
            follow()
        }
        Component.onCompleted: follow()

        delegate: T.AbstractButton {
            id: item

            required property fileEntry entry
            required property int index
            readonly property bool isCurrent: ListView.isCurrentItem

            // One that waits for another picture is not there for assistive programs either.
            ListView.onPooled: visible = false
            ListView.onReused: visible = true

            width: Theme.stripWidth
            height: Theme.stripHeight
            hoverEnabled: true
            focusPolicy: Qt.NoFocus
            text: Albums.nameOf(entry)
            Accessible.role: Accessible.ListItem
            Accessible.name: text
            Accessible.selectable: true
            Accessible.selected: isCurrent
            Accessible.onPressAction: click()
            onClicked: root.chosen(index)

            contentItem: SmallPicture {
                entry: item.entry
                radius: Theme.stripRadius
                ground: Theme.stageFill2
                ink: Theme.stageInk3
                opacity: item.isCurrent || item.hovered || Theme.highContrast ? 1 : Theme.stripOpacity

                Rectangle {
                    anchors.fill: parent
                    anchors.margins: -Theme.stripRing
                    visible: item.isCurrent
                    radius: Theme.stripRadius + Theme.stripRing
                    color: "transparent"
                    border.width: Theme.stripRing
                    border.color: "#ffffff"
                }
            }
        }
        Connections {
            target: root.pictures
            function onSelectionChanged() { list.follow() }
            function onCountChanged() { Qt.callLater(list.follow) }
        }
    }
    // A wheel has only one way.
    WheelHandler {
        acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
        onWheel: event => {
            const by = Math.abs(event.angleDelta.x) > Math.abs(event.angleDelta.y) ? event.angleDelta.x : event.angleDelta.y
            const least = list.originX - list.leftMargin
            const most = Math.max(least, list.originX + list.contentWidth + list.rightMargin - list.width)
            list.contentX = Math.max(least, Math.min(most, list.contentX - by))
        }
    }
}
