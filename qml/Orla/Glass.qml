import QtQuick

// .glass of design/orla-kit.css: a translucent surface with a light edge, a thin rim and a shadow. The compositor blurs
// what is behind it, so its window has to tell the same area to WindowShape.
Rectangle {
    id: root

    // How much less transparent than the bar: menus and panels.
    property real density: 0
    property var shadow: Theme.shadow2
    // A strip that touches the edges of the monitor only has a line.
    property bool strip: false

    color: Theme.denserFrame(density)

    OuterShadow {
        z: -1
        layers: root.strip ? [] : root.shadow
        radius: root.radius
    }
    Rectangle {
        anchors.fill: parent
        anchors.margins: -1
        radius: root.radius > 0 ? root.radius + 1 : 0
        color: "transparent"
        border.width: 1
        border.color: root.strip ? Theme.controlLine : Theme.highContrast ? Theme.controlLine : Theme.rim
    }
    InnerLine {
        visible: !root.strip
        border.color: Theme.edge
    }
}
