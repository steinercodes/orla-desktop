import QtQuick
import QtQuick.Shapes

// "overflow: hidden" with round corners: what is inside is drawn first in a picture, and then only within the shape.
Item {
    id: root

    default property alias content: inside.data
    property real radius: 0
    // A list may make its items in several steps, and draw between them. Until the last one there is no picture.
    property bool ready: false

    Component.onCompleted: ready = true

    Item {
        id: inside

        anchors.fill: parent
        visible: false
        layer.enabled: true
        layer.smooth: true
    }
    Shape {
        anchors.fill: parent
        visible: root.ready
        preferredRendererType: Theme.shapeRenderer

        ShapePath {
            strokeWidth: -1
            fillItem: root.ready ? inside : null

            PathRectangle {
                width: root.width
                height: root.height
                radius: root.radius
            }
        }
    }
}
