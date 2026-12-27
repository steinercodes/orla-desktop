import QtQuick
import QtQuick.Templates as T

// .rng in design/orla-kit.css, only horizontal.
T.Slider {
    id: root

    // The name for assistive programs, always needed.
    property string label: ""
    // The values above this one are not the usual ones: a mark shows where they begin, and their part has another color.
    property real usual: to
    readonly property bool goesOn: usual < to
    // The middle of the knob, when it is there.
    readonly property real markPosition: goesOn ? (usual - from) / (to - from) * (width - Theme.sliderKnobSize) + Theme.sliderKnobSize / 2 : width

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
        Rectangle {
            visible: root.goesOn && root.value > root.usual
            x: root.markPosition
            width: parent.width * root.visualPosition - x
            height: parent.height
            topRightRadius: root.visualPosition < 1 ? 0 : parent.radius
            bottomRightRadius: topRightRadius
            color: Theme.danger
        }
        Rectangle {
            visible: root.goesOn
            z: -1
            x: root.markPosition - width / 2
            y: (parent.height - height) / 2
            width: Theme.sliderMarkWidth
            height: Theme.sliderMarkHeight
            radius: width / 2
            color: Theme.ink3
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
