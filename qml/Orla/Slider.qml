import QtQuick
import QtQuick.Templates as T

// .rng in design/orla-kit.css, only horizontal.
T.Slider {
    id: root

    // The name for assistive programs, always needed.
    property string label: ""

    implicitWidth: 200
    // The drawing keeps its 22 pixels, and the pointer gets the 24 of spec 0011.
    implicitHeight: Math.max(Theme.sliderHeight, Theme.minimumTarget)
    opacity: enabled ? 1 : Theme.disabledOpacity
    layer.enabled: !enabled
    Accessible.name: label
    // The arrows are of the template. These are the other keys that a slider of a browser has.
    Keys.onPressed: event => {
        const page = Math.max(stepSize, (to - from) / 10)
        const wanted = new Map([[Qt.Key_Home, from], [Qt.Key_End, to], [Qt.Key_PageUp, value + page], [Qt.Key_PageDown, value - page]])
            .get(event.key)
        if (wanted === undefined) {
            return
        }
        const steps = stepSize > 0 ? Math.round((wanted - from) / stepSize) * stepSize : wanted - from
        value = Math.max(from, Math.min(to, from + steps))
        moved()
        event.accepted = true
    }

    background: Rectangle {
        y: (root.height - height) / 2
        width: root.width
        height: Theme.sliderTrackHeight
        radius: height / 2
        color: Theme.fill2

        Rectangle {
            width: parent.width * root.visualPosition
            height: parent.height
            radius: parent.radius
            // Straight at the end, which is behind the knob.
            topRightRadius: root.visualPosition < 1 ? 0 : radius
            bottomRightRadius: topRightRadius
            color: Theme.accent
        }
    }
    handle: Rectangle {
        id: knob

        x: root.visualPosition * (root.width - width)
        y: (root.height - height) / 2
        width: Theme.sliderKnobSize
        height: Theme.sliderKnobSize
        radius: height / 2
        color: Theme.knob
        scale: root.pressed ? Theme.sliderPressedScale : 1

        Behavior on scale {
            enabled: Theme.motionEnabled
            NumberAnimation { duration: Theme.pressDuration }
        }
        LayeredShadow {
            z: -2
            radius: knob.radius
            layers: Theme.sliderKnobShadow
        }
        Rectangle {
            z: -1
            anchors.fill: parent
            anchors.margins: -1
            radius: height / 2
            color: Theme.line2
        }
    }
    Item {
        y: (root.height - height) / 2
        width: root.width
        height: Theme.sliderHeight

        FocusRing {
            byKeyboard: root.visualFocus
            focused: root.activeFocus
            square: true
        }
    }
}
