import QtQuick
import QtQuick.Shapes

// Icon { name: "wifi"; iconColor: Theme.accent; iconSize: 18 }
Item {
    id: root
    property string name: ""
    property color iconColor: Theme.ink2
    property real iconSize: 18
    property bool filled: false
    property real strokeWidth: iconSize <= 15 ? 1.8 : 1.65

    implicitWidth: iconSize
    implicitHeight: iconSize

    Shape {
        width: 24
        height: 24
        scale: root.iconSize / 24
        transformOrigin: Item.TopLeft
        preferredRendererType: Theme.shapeRenderer
        ShapePath {
            strokeColor: root.iconColor
            strokeWidth: root.strokeWidth
            fillColor: root.filled ? root.iconColor : "transparent"
            capStyle: ShapePath.RoundCap
            joinStyle: ShapePath.RoundJoin
            PathSvg { path: IconPaths.paths[root.name] || "" }
        }
    }
}
