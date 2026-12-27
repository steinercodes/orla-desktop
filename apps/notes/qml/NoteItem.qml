import QtQuick
import QtQuick.Templates as T
import Orla

// A document of the side: .nav of design/orla-kit.css with the two lines of design/Notas.dc.html.
T.AbstractButton {
    id: root

    required property string title
    required property string detail
    property bool iconOnly: false

    signal menuWanted(x: real, y: real, byKeyboard: bool)

    implicitHeight: Theme.noteItemHeight
    leftPadding: iconOnly ? 0 : Theme.sideItemPadding
    rightPadding: leftPadding
    hoverEnabled: true
    focusPolicy: Qt.StrongFocus
    text: title
    Accessible.role: Accessible.ListItem
    Accessible.name: title
    Accessible.description: detail
    Accessible.selectable: true
    Accessible.selected: checked
    Accessible.onPressAction: click()

    Keys.onReturnPressed: event => { if (!event.isAutoRepeat) click() }
    Keys.onEnterPressed: event => { if (!event.isAutoRepeat) click() }
    Keys.onMenuPressed: menuWanted(Theme.sideItemPadding, height, true)

    TapHandler {
        acceptedButtons: Qt.RightButton
        onTapped: point => root.menuWanted(point.position.x, point.position.y, false)
    }
    background: Rectangle {
        radius: Theme.sideItemRadius
        color: root.checked ? Theme.selection : root.hovered ? Theme.fill : Qt.alpha(Theme.fill, 0)

        Behavior on color {
            enabled: Theme.motionEnabled
            ColorTransition {}
        }
        FocusRing {
            byKeyboard: root.visualFocus
            focused: root.activeFocus
            controlRadius: Theme.sideItemRadius
        }
    }
    contentItem: Item {
        AppIcon {
            id: icon

            x: root.iconOnly ? Math.round((parent.width - width) / 2) : 0
            anchors.verticalCenter: parent.verticalCenter
            name: "f-text"
            iconSize: Theme.noteItemIconSize
        }
        Column {
            visible: !root.iconOnly
            x: icon.width + Theme.noteItemGap
            anchors.verticalCenter: parent.verticalCenter
            width: parent.width - x

            Label {
                width: parent.width
                text: root.title
                color: root.checked || root.hovered ? Theme.ink : Theme.ink2
                weight: root.checked ? 600 : 400
                leading: Theme.noteItemLeading
                elide: Text.ElideRight
                Accessible.ignored: true
            }
            Label {
                width: parent.width
                text: root.detail
                size: Theme.f0
                color: Theme.frameInk3
                elide: Text.ElideRight
                Accessible.ignored: true
            }
        }
    }
}
