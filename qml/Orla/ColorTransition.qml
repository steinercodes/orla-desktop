import QtQuick

// A "transition: background var(--quick)" of design/orla-kit.css, for use inside a Behavior.
ColorAnimation {
    duration: Theme.quickDuration
    easing.type: Easing.BezierSpline
    easing.bezierCurve: Theme.standardCurve
}
