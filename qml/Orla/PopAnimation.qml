import QtQuick

// How menus and panels appear: .pop of design/orla-kit.css.
ParallelAnimation {
    id: root

    required property Item target

    NumberAnimation {
        target: root.target
        property: "opacity"
        from: Theme.motionEnabled ? 0 : 1
        to: 1
        duration: Theme.popDuration
    }
    NumberAnimation {
        target: root.target
        property: "scale"
        from: Theme.motionEnabled ? Theme.popScale : 1
        to: 1
        duration: Theme.popDuration
        easing.type: Easing.BezierSpline
        easing.bezierCurve: Theme.easingCurve
    }
}
