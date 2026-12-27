import QtQuick
import QtQuick.Templates as T
import Orla

// A button over the sea, with the colors of those of the lock screen: .lk of design/orla-kit.css.
T.AbstractButton {
    id: root

    // The one that goes on. The others are dark.
    property bool primary: false
    property string symbol: ""
    readonly property color ink: primary ? Theme.lockButtonInk : Theme.lockInk
    readonly property bool lit: hovered || down

    implicitWidth: Math.round(row.implicitWidth + 2 * Theme.welcomeButtonPadding)
    implicitHeight: Theme.lockControlHeight
    hoverEnabled: true
    focusPolicy: Qt.StrongFocus
    scale: down ? Theme.buttonPressedScale : 1
    Accessible.name: text
    Keys.onReturnPressed: event => { if (!event.isAutoRepeat) click() }
    Keys.onEnterPressed: event => { if (!event.isAutoRepeat) click() }

    Behavior on scale {
        enabled: Theme.motionEnabled
        NumberAnimation { duration: Theme.pressDuration }
    }

    background: Rectangle {
        radius: height / 2
        color: root.primary ? (root.lit ? Theme.lockLitButton : Theme.lockButton)
            : Theme.highContrast ? Theme.lockContrast : root.lit ? Theme.lockLitGlass : Theme.lockGlass

        Behavior on color {
            enabled: Theme.motionEnabled
            ColorTransition {}
        }
        LayeredShadow {
            z: -1
            visible: root.primary
            radius: parent.radius
            layers: Theme.mediaStartShadow
        }
        InnerLine {
            visible: !root.primary && Theme.highContrast
            border.color: Theme.lockInk
        }
        FocusRing {
            byKeyboard: root.visualFocus
            focused: root.activeFocus
            controlRadius: parent.radius
            line: Theme.lockInk
        }
    }
    contentItem: Item {
        Row {
            id: row

            anchors.centerIn: parent
            spacing: Theme.buttonGap

            Label {
                anchors.verticalCenter: parent.verticalCenter
                text: root.text
                size: Theme.f3
                weight: root.primary ? 650 : 550
                color: root.ink
                Accessible.ignored: true
            }
            Icon {
                anchors.verticalCenter: parent.verticalCenter
                visible: root.symbol !== ""
                name: root.symbol
                iconColor: root.ink
            }
        }
    }
}
