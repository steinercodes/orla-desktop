import QtQuick
import Orla

NumberAnimation {
    duration: Theme.motionEnabled ? Theme.lockStageDuration : 0
    easing.type: Easing.BezierSpline
    easing.bezierCurve: Theme.easingCurve
}
