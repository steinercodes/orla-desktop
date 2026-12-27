import QtQuick
import QtQuick.Templates as T
import Orla

// .lkgo in design/orla-kit.css.
T.Button {
    id: root

    implicitHeight: Theme.lockControlHeight
    hoverEnabled: true
    focusPolicy: Qt.TabFocus
    opacity: enabled ? 1 : .55
    scale: down ? .97 : 1
    Accessible.name: text

    Keys.onReturnPressed: event => { if (!event.isAutoRepeat) click() }
    Keys.onEnterPressed: event => { if (!event.isAutoRepeat) click() }

    background: Rectangle {
        radius: height / 2
        color: root.hovered ? Theme.lockLitButton : Theme.lockButton

        LockFocusRing {
            shown: root.visualFocus
            radius: height / 2
        }
    }
    contentItem: LockLabel {
        text: root.text
        color: Theme.lockButtonInk
        weight: 650
        horizontalAlignment: Text.AlignHCenter
    }
}
