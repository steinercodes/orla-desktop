import QtQuick
import QtQuick.Templates as T
import Orla

// .ovx of design/orla-kit.css: closes or removes what it lies on, and is only seen when that is used.
T.AbstractButton {
    id: root

    property bool shown: false
    readonly property bool seen: shown || visualFocus || hovered

    implicitWidth: Theme.roundButtonSize
    implicitHeight: Theme.roundButtonSize
    hoverEnabled: true
    opacity: seen ? 1 : 0
    scale: seen ? 1 : Theme.roundButtonHiddenScale
    Accessible.name: text

    Keys.onReturnPressed: event => { if (!event.isAutoRepeat) click() }
    Keys.onEnterPressed: event => { if (!event.isAutoRepeat) click() }

    Behavior on opacity {
        enabled: Theme.motionEnabled
        NumberAnimation { duration: Theme.swatchDuration }
    }
    Behavior on scale {
        enabled: Theme.motionEnabled
        NumberAnimation {
            duration: Theme.previewDuration
            easing.type: Easing.BezierSpline
            easing.bezierCurve: Theme.easingCurve
        }
    }

    background: Rectangle {
        radius: height / 2
        color: root.hovered || root.down ? Theme.danger : Theme.raised

        Behavior on color {
            enabled: Theme.motionEnabled
            ColorTransition {}
        }
        OuterShadow {
            z: -1
            layers: Theme.shadow1
            radius: parent.radius
        }
        Rectangle {
            anchors.fill: parent
            anchors.margins: -1
            radius: height / 2
            color: "transparent"
            border.width: 1
            border.color: Theme.rim
        }
        FocusRing {
            byKeyboard: root.visualFocus
            focused: root.activeFocus
            controlRadius: parent.radius
            line: Theme.overviewInk
        }
    }
    contentItem: Item {
        Icon {
            anchors.centerIn: parent
            name: "x"
            iconSize: Theme.smallIconSize
            iconColor: root.hovered || root.down ? Theme.dangerInk : Theme.ink
        }
    }
}
