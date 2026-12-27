import QtQuick
import QtQuick.Templates as T

// An item of a menu: .menu button of design/orla-kit.css. The pointer and the keyboard mark it in the same way.
T.AbstractButton {
    id: root

    property string symbol: ""
    // The keys that do the same.
    property string keys: ""
    property bool danger: false
    property bool followsPointer: true
    readonly property bool lit: activeFocus && enabled

    function follow() {
        if (hovered && followsPointer) {
            forceActiveFocus(Qt.MouseFocusReason)
        }
    }

    implicitWidth: 2 * Theme.menuItemPadding + Theme.iconSize + Theme.menuItemGap + Math.ceil(label.implicitWidth)
        + Theme.menuItemGap + Math.ceil(hint.implicitWidth)
    implicitHeight: Theme.menuItemHeight
    hoverEnabled: true
    opacity: enabled ? 1 : Theme.menuDisabledOpacity
    layer.enabled: !enabled
    Accessible.role: checkable ? Accessible.CheckBox : Accessible.MenuItem
    Accessible.name: text
    Accessible.description: keys
    Accessible.checkable: checkable
    Accessible.checked: checked
    onHoveredChanged: follow()
    onFollowsPointerChanged: follow()
    Keys.onReturnPressed: event => { if (!event.isAutoRepeat) click() }
    Keys.onEnterPressed: event => { if (!event.isAutoRepeat) click() }

    background: Rectangle {
        radius: Theme.menuItemRadius
        color: root.lit ? Theme.accent : "transparent"
    }
    contentItem: Item {
        Icon {
            x: Theme.menuItemPadding
            anchors.verticalCenter: parent.verticalCenter
            name: root.symbol
            iconSize: Theme.iconSize
            iconColor: root.lit ? Theme.accentInk : root.danger ? Theme.danger : Theme.frameInk3
        }
        Label {
            id: label

            x: Theme.menuItemPadding + Theme.iconSize + Theme.menuItemGap
            width: hint.x - Theme.menuItemGap - x
            anchors.verticalCenter: parent.verticalCenter
            text: root.text
            color: root.lit ? Theme.accentInk : root.danger ? Theme.danger : Theme.ink
            elide: Text.ElideRight
            Accessible.ignored: true
        }
        Label {
            id: hint

            x: parent.width - Theme.menuItemPadding - width
            anchors.verticalCenter: parent.verticalCenter
            text: root.keys
            size: Theme.f0
            tabularDigits: true
            color: root.lit ? Theme.accentInk : Theme.frameInk3
            Accessible.ignored: true
        }
    }
}
