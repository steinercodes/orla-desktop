import QtQuick
import QtQuick.Templates as T

// .sw in design/orla-kit.css. The text is not shown: it is the name for assistive programs, and always needed.
T.Switch {
    id: root

    implicitWidth: Theme.switchWidth
    implicitHeight: Theme.switchHeight
    hoverEnabled: true
    opacity: enabled ? 1 : Theme.disabledOpacity
    layer.enabled: !enabled
    Accessible.role: Accessible.Switch
    Accessible.name: text

    Keys.onReturnPressed: event => { if (!event.isAutoRepeat) click() }
    Keys.onEnterPressed: event => { if (!event.isAutoRepeat) click() }

    indicator: Rectangle {
        implicitWidth: Theme.switchWidth
        implicitHeight: Theme.switchHeight
        radius: height / 2
        color: root.checked ? Theme.accent : Theme.fill2

        Behavior on color {
            enabled: Theme.motionEnabled
            ColorTransition { duration: Theme.switchDuration }
        }
        InnerLine {
            visible: !root.checked
            border.color: Theme.line2
        }
        FocusRing {
            byKeyboard: root.visualFocus
            focused: root.activeFocus
            controlRadius: parent.radius
        }
        Rectangle {
            id: knob

            x: Theme.switchKnobMargin + Theme.switchTravel * root.visualPosition
            y: Theme.switchKnobMargin
            width: root.down ? Theme.switchKnobPressedWidth : Theme.switchKnobSize
            height: Theme.switchKnobSize
            radius: height / 2
            color: root.checked ? Theme.accentInk : Theme.knob

            LayeredShadow {
                z: -1
                radius: knob.radius
                layers: Theme.switchKnobShadow
            }
            Behavior on x {
                enabled: Theme.motionEnabled && !root.pressed
                NumberAnimation {
                    duration: Theme.switchDuration
                    easing.type: Easing.BezierSpline
                    easing.bezierCurve: Theme.easingCurve
                }
            }
            Behavior on width {
                enabled: Theme.motionEnabled
                NumberAnimation { duration: Theme.quickDuration }
            }
        }
    }
}
