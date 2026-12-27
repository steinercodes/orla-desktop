import QtQuick
import Orla

// Fill and inner edge of .glass in design/orla-kit.css; outer rim and shadows are out of scope.
Rectangle {
    id: root

    property bool fillVisible: true

    color: fillVisible ? Theme.frame : "transparent"

    Rectangle {
        anchors.fill: parent
        radius: root.radius
        color: "transparent"
        border.width: 1
        border.color: Theme.edge
        visible: root.fillVisible
    }
}
