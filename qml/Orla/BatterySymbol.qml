import QtQuick
import QtQuick.Shapes

// How full the battery is, as the bar of design/Main.dc.html shows it. It is red when it needs energy soon.
Item {
    id: root

    property int percent: 0
    property bool charging: false
    // Below this, in percent.
    property int low: 20
    property color color: Theme.ink
    readonly property color levelColor: charging ? Theme.charging : percent < low ? Theme.danger : color

    implicitWidth: Theme.batteryWidth
    implicitHeight: Theme.batteryHeight

    Shape {
        width: 30
        height: 16
        // As an image of SVG: whole, and in the middle.
        scale: Math.min(root.width / width, root.height / height)
        anchors.centerIn: parent
        preferredRendererType: Theme.shapeRenderer

        ShapePath {
            strokeColor: Qt.alpha(root.color, .55)
            strokeWidth: 1.5
            fillColor: "transparent"

            PathRectangle { x: 1; y: 1.5; width: 24; height: 13; radius: 4.2 }
        }
        ShapePath {
            strokeColor: "transparent"
            fillColor: root.levelColor

            PathRectangle {
                x: 3.3
                y: 3.8
                width: Math.max(Theme.batteryLeastLevelWidth, Theme.batteryLevelWidth * root.percent / 100)
                height: 8.4
                // A lower level has a rounder end only as far as it fits.
                radius: Math.min(2.2, width / 2)
            }
        }
        ShapePath {
            strokeColor: Qt.alpha(root.color, .55)
            strokeWidth: 2
            fillColor: "transparent"
            capStyle: ShapePath.RoundCap
            startX: 27.3
            startY: 6

            PathLine { relativeX: 0; relativeY: 4 }
        }
    }
}
