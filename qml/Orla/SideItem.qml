import QtQuick
import QtQuick.Templates as T

// .nav in design/orla-kit.css: an entry of the side list, on the frame.
T.AbstractButton {
    id: root

    property string symbol: ""
    // As dark as the title of a window, where it is not one of a list.
    property bool strong: false
    // The current one of a list.
    property bool lit: checked
    // At its end, such as how many things are there.
    property string count: ""
    // Its text is only its name for assistive programs: .side.fold.
    property bool iconOnly: false

    implicitWidth: implicitContentWidth + leftPadding + rightPadding
    implicitHeight: Theme.sideItemHeight
    leftPadding: iconOnly ? 0 : Theme.sideItemPadding
    rightPadding: leftPadding
    hoverEnabled: true
    Accessible.role: Accessible.ListItem
    Accessible.name: text
    Accessible.description: count
    Accessible.selectable: true
    Accessible.selected: lit
    Accessible.onPressAction: click()

    Keys.onReturnPressed: event => { if (!event.isAutoRepeat) click() }
    Keys.onEnterPressed: event => { if (!event.isAutoRepeat) click() }

    background: Rectangle {
        radius: Theme.sideItemRadius
        color: root.lit ? Theme.selection : root.hovered ? Theme.fill : Qt.alpha(Theme.fill, 0)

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
        implicitWidth: label.x + label.implicitWidth

        Icon {
            id: icon

            x: root.iconOnly ? Math.round((parent.width - width) / 2) : 0
            anchors.verticalCenter: parent.verticalCenter
            visible: root.symbol !== ""
            name: root.symbol
            iconSize: Theme.iconSize
            iconColor: root.lit ? Theme.accent : root.hovered || root.strong ? Theme.ink : Theme.ink2
        }
        Label {
            id: label

            visible: !root.iconOnly
            x: icon.visible ? icon.width + Theme.sideItemGap : 0
            width: parent.width - x - (amount.text !== "" ? amount.width + Theme.sideItemGap : 0)
            height: parent.height
            text: root.text
            color: root.lit || root.hovered || root.strong ? Theme.ink : Theme.ink2
            weight: root.lit ? 600 : 400
            elide: Text.ElideRight
            Accessible.ignored: true
        }
        Label {
            id: amount

            visible: !root.iconOnly
            x: parent.width - width
            height: parent.height
            text: root.count
            size: Theme.f0
            weight: 500
            color: Theme.frameInk3
            tabularDigits: true
            Accessible.ignored: true
        }
    }
}
