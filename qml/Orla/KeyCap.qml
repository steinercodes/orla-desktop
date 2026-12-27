import QtQuick
import QtQuick.Shapes

// .kbd in design/orla-kit.css: a key of the keyboard.
Rectangle {
    id: root

    property string text: ""

    implicitWidth: words.implicitWidth + 2 * Theme.keyCapPadding
    implicitHeight: words.implicitHeight + 2 * Theme.keyCapVerticalPadding
    radius: Theme.keyCapRadius
    color: Theme.fill

    // inset 0 -1px 0: what is left at the bottom when the same shape goes one pixel up.
    Shape {
        anchors.fill: parent
        preferredRendererType: Theme.shapeRenderer

        ShapePath {
            strokeWidth: -1
            fillColor: Theme.line2
            startX: 0
            startY: root.height - root.radius

            PathArc { x: root.radius; y: root.height; radiusX: root.radius; radiusY: root.radius; direction: PathArc.Counterclockwise }
            PathLine { x: root.width - root.radius; y: root.height }
            PathArc { x: root.width; y: root.height - root.radius; radiusX: root.radius; radiusY: root.radius; direction: PathArc.Counterclockwise }
            PathLine { x: root.width; y: root.height - root.radius - 1 }
            PathArc { x: root.width - root.radius; y: root.height - 1; radiusX: root.radius; radiusY: root.radius }
            PathLine { x: root.radius; y: root.height - 1 }
            PathArc { x: 0; y: root.height - root.radius - 1; radiusX: root.radius; radiusY: root.radius }
            PathLine { x: 0; y: root.height - root.radius }
        }
    }
    Label {
        id: words

        x: Theme.keyCapPadding
        // The key is in the middle of its button, at half a pixel, and browsers put its text on the next whole one.
        y: Theme.keyCapVerticalPadding + 1
        text: root.text
        size: Theme.f0
        weight: 500
        leading: 1
        fixedWidth: true
        color: Theme.ink2
        Accessible.ignored: true
    }
}
