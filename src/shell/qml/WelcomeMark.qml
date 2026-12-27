pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Shapes
import Orla

// The two waves of Orla, which draw themselves: the markup of "Sobre" in design/Ajustes.dc.html.
Item {
    id: root

    property color ink: Theme.lockInk
    // From 0 to 1: how much of it is there.
    property real drawn: 1

    function draw() {
        if (Theme.motionEnabled) {
            drawing.restart()
        }
    }

    implicitWidth: Theme.welcomeMarkWidth
    implicitHeight: width * 42 / 66

    component Wave: Shape {
        id: wave

        required property string path
        // The part of the whole time that it takes.
        required property real from
        readonly property real part: Math.max(0, Math.min(1, (root.drawn - from) / .7))

        width: 64
        height: 40
        scale: root.width / 66
        transformOrigin: Item.TopLeft
        visible: part > 0
        preferredRendererType: Theme.shapeRenderer

        ShapePath {
            strokeColor: root.ink
            strokeWidth: 5
            fillColor: "transparent"
            capStyle: ShapePath.RoundCap
            trim.end: wave.part

            PathSvg { path: wave.path }
        }
    }

    Wave { from: 0; path: "M7 13c8.3-7.7 16.7-7.7 25 0s16.7 7.7 25 0" }
    Wave { from: .3; path: "M7 28c8.3-7.7 16.7-7.7 25 0s16.7 7.7 25 0" }
    NumberAnimation {
        id: drawing

        target: root
        property: "drawn"
        from: 0
        to: 1
        duration: Theme.welcomeMarkDuration
        easing.type: Easing.InOutCubic
    }
}
