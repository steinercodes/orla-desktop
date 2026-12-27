import QtQuick
import QtQuick.Templates as T

// button.tile in design/orla-kit.css, as the start of design/Ajustes.dc.html has it: a fact, and what it is about.
T.AbstractButton {
    id: root

    property string symbol: ""
    property string note: ""

    implicitWidth: Math.max(fact.implicitWidth, remark.implicitWidth) + 2 * Theme.tilePadding
    implicitHeight: remark.y + remark.height + Theme.tilePadding
    hoverEnabled: true
    opacity: enabled ? 1 : Theme.disabledOpacity
    layer.enabled: !enabled
    Accessible.name: note + ": " + text
    Keys.onReturnPressed: event => { if (!event.isAutoRepeat) click() }
    Keys.onEnterPressed: event => { if (!event.isAutoRepeat) click() }

    background: Rectangle {
        radius: Theme.tileRadius
        color: root.hovered || root.down ? Theme.fill2 : Theme.fill

        Behavior on color {
            enabled: Theme.motionEnabled
            ColorTransition {}
        }
        FocusRing {
            byKeyboard: root.visualFocus
            focused: root.activeFocus
            controlRadius: Theme.tileRadius
        }
    }
    contentItem: Item {
        Icon {
            id: icon

            x: Theme.tilePadding
            y: Theme.tilePadding
            name: root.symbol
            iconSize: Theme.iconSize
            iconColor: Theme.accent
        }
        Label {
            id: fact

            x: Theme.tilePadding
            y: icon.y + icon.height + Theme.tileGap
            width: root.width - 2 * x
            text: root.text
            weight: 650
            elide: Text.ElideRight
            Accessible.ignored: true
        }
        Label {
            id: remark

            x: Theme.tilePadding
            y: fact.y + fact.height
            width: fact.width
            text: root.note
            size: Theme.f1
            color: Theme.ink2
            wrapMode: Text.Wrap
            Accessible.ignored: true
        }
    }
}
