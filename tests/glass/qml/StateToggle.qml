import QtQuick
import QtQuick.Templates as T
import Orla

// Plain on/off row for the proof panel; not the Orla switch.
T.AbstractButton {
    id: root

    checkable: true
    implicitHeight: Theme.controlHeight
    Accessible.role: Accessible.CheckBox
    Accessible.name: text

    background: Rectangle {
        radius: Theme.buttonRadius
        color: root.checked ? Theme.accent : Theme.fill
        border.width: root.activeFocus ? 2 : 0
        border.color: Theme.ink
    }
    contentItem: Text {
        text: root.checked ? qsTr("%1: ligado").arg(root.text) : qsTr("%1: desligado").arg(root.text)
        color: root.checked ? Theme.accentInk : Theme.ink
        font.pixelSize: Theme.f2
        leftPadding: 12
        verticalAlignment: Text.AlignVCenter
    }
}
