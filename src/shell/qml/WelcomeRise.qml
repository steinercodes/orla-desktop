import QtQuick
import Orla

// Something that comes up from the water, after what is above it.
Item {
    id: root

    default property alias content: inside.data
    // Its place among the others.
    property int order: 0
    property bool shown: true

    implicitWidth: inside.childrenRect.width
    implicitHeight: inside.childrenRect.height
    onShownChanged: {
        coming.stop()
        leaving.stop()
        if (!Theme.motionEnabled) {
            inside.opacity = shown ? 1 : 0
            shift.y = 0
        } else if (shown) {
            inside.opacity = 0
            coming.restart()
        } else {
            leaving.restart()
        }
    }
    Component.onCompleted: {
        if (shown) {
            shownChanged()
        }
    }

    Item {
        id: inside

        width: parent.width
        height: parent.height
        opacity: 0
        visible: opacity > 0
        transform: Translate { id: shift }
    }
    SequentialAnimation {
        id: coming

        PropertyAction { target: shift; property: "y"; value: Theme.welcomeRiseDistance }
        PauseAnimation { duration: root.order * Theme.welcomeRiseStep }
        ParallelAnimation {
            NumberAnimation {
                target: inside
                property: "opacity"
                to: 1
                duration: Theme.welcomeRiseDuration
                easing.type: Easing.OutCubic
            }
            NumberAnimation {
                target: shift
                property: "y"
                to: 0
                duration: Theme.welcomeRiseDuration
                easing.type: Easing.BezierSpline
                easing.bezierCurve: Theme.easingCurve
            }
        }
    }
    NumberAnimation {
        id: leaving

        target: inside
        property: "opacity"
        to: 0
        duration: Theme.quickDuration
    }
}
