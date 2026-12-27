pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Orla
import Orla.Files

// The applications of an ApplicationCase, those that are made for the type first.
Column {
    id: root

    required property ApplicationCase subject

    // Without looking at the button: a second click on one of them.
    signal picked()

    function begin() {
        list.positionViewAtBeginning()
        list.currentIndex = subject.chosen === "" ? -1 : 0
        list.forceActiveFocus(Qt.TabFocusReason)
    }

    visible: subject.applications.length > 0
    spacing: Theme.dialogSpacing

    ListView {
        id: list

        width: root.width
        height: Math.min(contentHeight, Theme.applicationListHeight)
        visible: count > 0
        clip: true
        model: root.subject.applications
        boundsBehavior: Flickable.StopAtBounds
        acceptedButtons: Qt.NoButton
        activeFocusOnTab: true
        keyNavigationEnabled: true
        Accessible.role: Accessible.List
        Accessible.name: qsTr("Applications")
        onCurrentIndexChanged: {
            if (activeFocus && currentIndex >= 0) {
                root.subject.chosen = root.subject.applications[currentIndex].id
            }
        }

        delegate: T.AbstractButton {
            id: option

            required property int index
            required property fileApplication modelData
            readonly property bool isChosen: root.subject.chosen === modelData.id

            width: ListView.view.width
            height: Theme.applicationRowHeight
            hoverEnabled: true
            focusPolicy: Qt.NoFocus
            text: modelData.name
            Accessible.role: Accessible.RadioButton
            Accessible.name: text
            Accessible.description: index < root.subject.suited ? qsTr("Made for this type") : ""
            Accessible.checkable: true
            Accessible.checked: isChosen
            onClicked: {
                list.currentIndex = index
                root.subject.chosen = modelData.id
                list.forceActiveFocus(Qt.MouseFocusReason)
            }
            onDoubleClicked: root.picked()

            background: Rectangle {
                radius: Theme.fileRowRadius
                color: option.isChosen ? Theme.selection : option.hovered ? Theme.fill : "transparent"

                FocusRing {
                    inset: true
                    byKeyboard: option.isChosen && list.activeFocus
                    focused: option.isChosen && list.activeFocus
                    controlRadius: Theme.fileRowRadius
                }
            }
            contentItem: Item {
                ApplicationIcon {
                    id: icon

                    x: Theme.fileRowPadding
                    anchors.verticalCenter: parent.verticalCenter
                    name: option.modelData.ownIcon ? "" : option.modelData.icon
                    ownName: option.modelData.ownIcon ? option.modelData.icon : ""
                    iconSize: Theme.fileRowIconSize
                }
                Label {
                    x: icon.x + icon.width + Theme.fileRowIconGap
                    width: parent.width - x - Theme.fileRowPadding
                    height: parent.height
                    text: option.text
                    elide: Text.ElideRight
                    Accessible.ignored: true
                }
            }
        }

        ScrollBar {
            parent: list
            x: list.width - width
            height: list.height
            orientation: Qt.Vertical
            size: list.visibleArea.heightRatio
            position: list.visibleArea.yPosition
            near: true
            onPositionChanged: {
                if (pressed) {
                    list.contentY = position * list.contentHeight
                }
            }
        }
    }
    MarkRow {
        width: root.width
        text: qsTr("Always for: %1").arg(root.subject.entries[0]?.typeName ?? "")
        name: qsTr("Always use this application for this type")
        checked: root.subject.always
        onToggled: marked => root.subject.always = marked
    }
}
