pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Orla

// .lkb in design/orla-kit.css, with or without glass.
T.Button {
    id: root

    property string symbol
    property Item blurredBackdrop: null
    property bool active: false
    property bool filled: false
    property real diameter: Theme.lockButtonSize

    implicitWidth: diameter
    implicitHeight: diameter
    hoverEnabled: true
    focusPolicy: Qt.TabFocus
    opacity: enabled ? 1 : .5
    scale: down ? .94 : 1
    Accessible.name: text

    Keys.onReturnPressed: event => { if (!event.isAutoRepeat) click() }
    Keys.onEnterPressed: event => { if (!event.isAutoRepeat) click() }

    background: Item {
        Loader {
            anchors.fill: parent
            active: root.blurredBackdrop !== null
            sourceComponent: GlassSurface {
                blurredBackdrop: root.blurredBackdrop
                radius: root.diameter / 2
            }
        }
        Rectangle {
            anchors.fill: parent
            radius: root.diameter / 2
            color: Qt.alpha(Theme.lockInk, root.hovered || root.active ? .2 : 0)

            Behavior on color {
                ColorAnimation { duration: Theme.motionEnabled ? 150 : 0 }
            }
        }
        LockFocusRing {
            shown: root.visualFocus
            radius: height / 2
        }
    }
    contentItem: Item {
        Icon {
            anchors.centerIn: parent
            name: root.symbol
            filled: root.filled
            iconColor: Theme.lockInk
        }
    }
}
