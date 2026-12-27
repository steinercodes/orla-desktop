pragma ComponentBehavior: Bound
import QtQuick
import Orla
import Orla.Settings

// The small picture of a style: .mini of design/orla-kit.css and O.mini() of design/orla-janelas.js.
Item {
    id: root

    required property arrangement arrangement
    required property int windowRadius
    property string wallpaper: Desktop.wallpaper

    // As every picture of a style in the design.
    implicitHeight: width * 10 / 16

    function colorOf(name) {
        switch (name) {
        case "frame":
            return Qt.alpha(Theme.frameBase, Theme.pictureFrameOpacity)
        case "sheet":
            return Theme.sheet
        case "ink3":
            return Theme.ink3
        case "accent":
            return Theme.accent
        case "selection2":
            return Theme.selection2
        case "icon":
            return Theme.pictureIcon
        default:
            return Theme.accentColor(name)
        }
    }

    Image {
        id: picture

        anchors.fill: parent
        source: Wallpapers.picture(root.wallpaper, Theme.dark)
        sourceSize.width: 480
        fillMode: Image.PreserveAspectCrop
        asynchronous: true
    }
    Repeater {
        model: Styles.parts(root.arrangement, root.windowRadius)

        Rectangle {
            required property miniaturePart modelData

            x: modelData.area.x / 160 * root.width
            y: modelData.area.y / 100 * root.height
            width: modelData.area.width / 160 * root.width
            height: modelData.area.height / 100 * root.height
            radius: Math.min(modelData.radius, width / 2, height / 2)
            color: root.colorOf(modelData.color)
            opacity: modelData.opacity
            z: modelData.layer

            Rectangle {
                anchors.fill: parent
                anchors.margins: -1
                visible: parent.modelData.raised
                radius: parent.radius + 1
                color: "transparent"
                border.color: Theme.line2
            }
            LayeredShadow {
                visible: parent.modelData.raised
                z: -1
                radius: parent.radius
                layers: parent.modelData.raised ? Theme.pictureShadow : []
            }
        }
    }
}
