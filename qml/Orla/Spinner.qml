pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Shapes

// .spin in design/orla-kit.css: something is on its way.
Item {
    id: root

    property string text: qsTr("Wait")

    implicitWidth: Theme.spinnerSize
    implicitHeight: Theme.spinnerSize
    Accessible.role: Accessible.Animation
    Accessible.name: text

    component Ring: ShapePath {
        id: ring

        property real start: 0
        property real sweep: 360

        strokeWidth: Theme.spinnerWidth
        fillColor: "transparent"
        capStyle: ShapePath.FlatCap

        PathAngleArc {
            centerX: root.width / 2
            centerY: root.height / 2
            radiusX: (root.width - Theme.spinnerWidth) / 2
            radiusY: radiusX
            startAngle: ring.start
            sweepAngle: ring.sweep
        }
    }

    Shape {
        anchors.fill: parent
        preferredRendererType: Theme.shapeRenderer

        Ring { strokeColor: Theme.fill2 }
        // The upper border of a circle is a quarter of it.
        Ring {
            strokeColor: Theme.accent
            start: -135
            sweep: 90
        }
        RotationAnimator on rotation {
            running: root.visible && Theme.motionEnabled
            from: 0
            to: 360
            duration: Theme.spinnerDuration
            loops: Animation.Infinite
        }
    }
}
