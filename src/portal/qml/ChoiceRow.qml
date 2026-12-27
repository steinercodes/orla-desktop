import QtQuick
import QtQuick.Templates as T
import Orla
import Orla.Portal

// .nav of design/orla-kit.css as one of several choices.
T.AbstractButton {
    id: root

    required property choice entry
    property string symbol: ""

    objectName: "choice:" + entry.id
    text: entry.name
    implicitHeight: Math.max(Theme.sideItemHeight, title.implicitHeight)
    leftPadding: Theme.sideItemPadding
    rightPadding: Theme.sideItemPadding
    hoverEnabled: true
    focusPolicy: Qt.StrongFocus
    Accessible.role: Accessible.RadioButton
    Accessible.name: entry.detail === "" ? entry.name : qsTr("%1, %2").arg(entry.name).arg(entry.detail)
    Accessible.checkable: true
    // The button writes over it when an assistive program starts.
    Accessible.onCheckableChanged: Accessible.checkable = true
    Accessible.checked: checked
    Accessible.onPressAction: click()

    Keys.onDownPressed: nextItemInFocusChain(true).forceActiveFocus(Qt.TabFocusReason)
    Keys.onUpPressed: nextItemInFocusChain(false).forceActiveFocus(Qt.BacktabFocusReason)
    Keys.onReturnPressed: event => { if (!event.isAutoRepeat) click() }
    Keys.onEnterPressed: event => { if (!event.isAutoRepeat) click() }

    background: Rectangle {
        radius: Theme.sideItemRadius
        color: root.checked ? Theme.selection : root.hovered ? Theme.fill : Qt.alpha(Theme.fill, 0)

        Behavior on color {
            enabled: Theme.motionEnabled
            ColorTransition {}
        }
        FocusRing {
            inset: true
            byKeyboard: root.visualFocus
            focused: root.activeFocus
            controlRadius: Theme.sideItemRadius
        }
    }
    contentItem: Item {
        Icon {
            anchors.verticalCenter: parent.verticalCenter
            visible: root.symbol !== ""
            name: root.symbol
            iconSize: Theme.iconSize
            iconColor: root.checked ? Theme.accent : title.color
        }
        ApplicationIcon {
            anchors.verticalCenter: parent.verticalCenter
            visible: root.symbol === ""
            name: root.entry.ownIcon ? "" : root.entry.icon
            ownName: root.entry.ownIcon ? root.entry.icon : ""
            iconSize: Theme.iconSize
        }
        Label {
            id: title

            anchors.verticalCenter: parent.verticalCenter
            x: Theme.iconSize + Theme.sideItemGap
            width: detail.x - x - (detail.text === "" ? 0 : Theme.sideItemGap)
            text: root.entry.name
            elide: Text.ElideRight
            color: root.checked || root.hovered ? Theme.ink : Theme.ink2
            weight: root.checked ? 600 : 400
            Accessible.ignored: true
        }
        Label {
            id: detail

            // The name comes first when there is no room for both.
            readonly property real room: Math.max(parent.width * .3, parent.width - title.x - title.implicitWidth - Theme.sideItemGap)

            anchors.verticalCenter: parent.verticalCenter
            x: parent.width - width
            width: Math.min(implicitWidth, room)
            text: root.entry.detail
            elide: Text.ElideRight
            color: Theme.ink3
            size: Theme.f1
            Accessible.ignored: true
        }
    }
}
