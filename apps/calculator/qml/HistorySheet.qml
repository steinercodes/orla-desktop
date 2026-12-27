pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Orla

// The last calculations, in the place of the keys.
ContentSheet {
    id: root

    required property Calculator calculator

    signal chosen(row: int)

    function takeKeyboard() {
        list.positionViewAtBeginning()
        list.itemAtIndex(0)?.forceActiveFocus(Qt.TabFocusReason)
    }

    radius: Theme.calcHistoryRadius

    ListView {
        id: list

        function step(by) {
            const next = currentIndex + by
            if (next >= 0 && next < count) {
                positionViewAtIndex(next, ListView.Contain)
                itemAtIndex(next)?.forceActiveFocus(Qt.TabFocusReason)
            }
        }

        x: Theme.calcHistoryPadding
        width: root.width - 2 * x
        height: root.height
        topMargin: Theme.calcHistoryPadding
        bottomMargin: Theme.calcHistoryPadding
        model: root.calculator.history
        boundsBehavior: Flickable.StopAtBounds
        acceptedButtons: Qt.NoButton
        // The current one is where the keyboard is.
        highlightFollowsCurrentItem: false
        Accessible.role: Accessible.List
        Accessible.name: qsTr("History")

        delegate: T.AbstractButton {
            id: item

            required property calculation entry
            required property int index

            width: list.width
            height: Theme.calcHistoryItemHeight
            leftPadding: Theme.sideItemPadding
            rightPadding: Theme.sideItemPadding
            hoverEnabled: true
            focusPolicy: Qt.StrongFocus
            // One stop for the Tab key.
            activeFocusOnTab: activeFocus || index === 0
            text: qsTr("%1, result %2").arg(entry.written).arg(entry.result)
            Accessible.role: Accessible.ListItem
            Accessible.name: text
            Accessible.onPressAction: click()
            onActiveFocusChanged: {
                if (activeFocus) {
                    list.currentIndex = index
                }
            }
            onClicked: root.chosen(index)
            Keys.onReturnPressed: event => { if (!event.isAutoRepeat) click() }
            Keys.onEnterPressed: event => { if (!event.isAutoRepeat) click() }
            Keys.onUpPressed: list.step(-1)
            Keys.onDownPressed: list.step(1)

            background: Rectangle {
                radius: Theme.sideItemRadius
                color: item.hovered ? Theme.fill : Qt.alpha(Theme.fill, 0)

                Behavior on color {
                    enabled: Theme.motionEnabled
                    ColorTransition {}
                }
                FocusRing {
                    byKeyboard: item.visualFocus
                    focused: item.activeFocus
                    controlRadius: Theme.sideItemRadius
                }
            }
            contentItem: Item {
                TextColumn {
                    anchors.verticalCenter: parent.verticalCenter
                    width: parent.width

                    Label {
                        width: parent.width
                        text: item.entry.written
                        size: Theme.f1
                        color: Theme.ink3
                        tabularDigits: true
                        horizontalAlignment: Text.AlignRight
                        elide: Text.ElideRight
                        Accessible.ignored: true
                    }
                    Label {
                        width: parent.width
                        text: item.entry.result
                        color: item.hovered ? Theme.ink : Theme.ink2
                        weight: 600
                        tabularDigits: true
                        horizontalAlignment: Text.AlignRight
                        elide: Text.ElideRight
                        Accessible.ignored: true
                    }
                }
            }
        }
    }
    Column {
        anchors.horizontalCenter: parent.horizontalCenter
        y: Theme.calcHistoryPadding + Math.round((Math.max(Theme.calcEmptyHeight, implicitHeight) - height) / 2)
        width: parent.width - 2 * (Theme.calcHistoryPadding + Theme.emptyPadding)
        visible: root.calculator.count === 0
        spacing: Theme.emptyGap

        Label {
            width: parent.width
            text: qsTr("No history")
            size: Theme.f3
            weight: 600
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
        }
        Label {
            width: parent.width
            text: qsTr("Your calculations appear here.")
            color: Theme.ink3
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
        }
    }
    ScrollBar {
        x: parent.width - width
        height: parent.height
        orientation: Qt.Vertical
        size: list.visibleArea.heightRatio
        position: list.visibleArea.yPosition
        near: hover.hovered
        onPositionChanged: {
            if (pressed) {
                list.contentY = position * list.contentHeight
            }
        }
    }
    HoverHandler { id: hover }
}
