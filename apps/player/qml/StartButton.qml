import QtQuick
import QtQuick.Templates as T
import Orla

// The large button in the middle of the stage, while nothing plays.
T.AbstractButton {
    id: root

    implicitWidth: Theme.mediaStartSize
    implicitHeight: Theme.mediaStartSize
    hoverEnabled: true
    focusPolicy: Qt.StrongFocus
    text: qsTr("Play")
    scale: down ? Theme.buttonPressedScale : 1
    Accessible.name: text
    Keys.onReturnPressed: event => { if (!event.isAutoRepeat) click() }
    Keys.onEnterPressed: event => { if (!event.isAutoRepeat) click() }

    Behavior on scale {
        enabled: Theme.motionEnabled
        NumberAnimation { duration: Theme.pressDuration }
    }

    background: Rectangle {
        radius: width / 2
        color: Theme.mediaInk

        LayeredShadow {
            z: -1
            anchors.fill: parent
            layers: Theme.mediaStartShadow
            radius: parent.radius
        }
        FocusRing {
            byKeyboard: root.visualFocus
            focused: root.activeFocus
            controlRadius: parent.radius
            line: Theme.stageAccent
        }
    }
    contentItem: Item {
        Icon {
            anchors.centerIn: parent
            name: "play"
            iconSize: Theme.mediaStartSymbol
            iconColor: Theme.mediaStartInk
            filled: true
        }
    }
}
