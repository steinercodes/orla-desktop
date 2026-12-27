import QtQuick
import QtQuick.Templates as T
import Orla

// A virtual desktop, by its number: .pg of design/orla-kit.css.
T.AbstractButton {
    id: root

    property string label: ""
    property string symbol: ""
    property bool current: false
    // Inside of an island of the bar it is a little darker.
    property bool raised: false

    height: Theme.pageHeight
    hoverEnabled: true
    Accessible.role: Accessible.RadioButton
    Accessible.name: text
    checkable: true
    checked: current
    // A click changes it, whatever comes of the request.
    onClicked: checked = Qt.binding(() => current)
    Keys.onReturnPressed: event => { if (!event.isAutoRepeat) click() }
    Keys.onEnterPressed: event => { if (!event.isAutoRepeat) click() }

    background: Rectangle {
        radius: Theme.pageRadius
        color: root.current ? Theme.accent : root.raised || root.hovered ? Theme.fill2 : Theme.fill

        Behavior on color {
            enabled: Theme.motionEnabled
            ColorTransition {}
        }
        FocusRing {
            byKeyboard: root.visualFocus
            focused: root.activeFocus
            controlRadius: Theme.pageRadius
        }
    }
    contentItem: Item {
        readonly property color ink: root.current ? Theme.accentInk : root.hovered && !root.raised ? Theme.ink : Theme.ink2

        Label {
            anchors.centerIn: parent
            visible: root.symbol === ""
            text: root.label
            size: Theme.f0
            weight: 650
            tabularDigits: true
            color: parent.ink
            Accessible.ignored: true
        }
        Icon {
            anchors.centerIn: parent
            visible: root.symbol !== ""
            name: root.symbol
            iconSize: Theme.smallIconSize
            iconColor: parent.ink
        }
    }
}
