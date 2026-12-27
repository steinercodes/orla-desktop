import QtQuick

// .sheet in design/orla-kit.css: the raised surface of a window's content. It is always opaque, also over glass.
Item {
    id: root

    default property alias content: area.data
    property real radius: Theme.sheetRadius
    property color ground: Theme.sheet
    property color edge: Theme.line

    Rectangle {
        anchors.fill: parent
        anchors.margins: -1
        radius: root.radius > 0 ? root.radius + 1 : 0
        color: "transparent"
        border.width: 1
        border.color: root.edge
    }
    Rectangle {
        id: area

        anchors.fill: parent
        radius: root.radius
        color: root.ground
        clip: true
    }
}
