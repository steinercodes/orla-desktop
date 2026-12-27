import QtQuick

// "box-shadow: inset 0 0 0 1px" of design/orla-kit.css: a line over the edge of its parent. The border of a Rectangle
// is not the same, because Qt does not paint the fill under it.
Rectangle {
    anchors.fill: parent
    radius: (parent as Rectangle)?.radius ?? 0
    color: "transparent"
    border.width: 1
    border.color: Theme.controlLine
}
