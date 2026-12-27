import QtQuick
import Orla
import Orla.Settings

// One of the five wallpapers of the design, to choose: .pick of design/orla-kit.css, as in design/Ajustes.dc.html.
ChoiceCard {
    id: root

    required property string wallpaper

    text: Wallpapers.names[wallpaper]

    RoundedClip {
        width: parent.width
        height: Math.round(width * 5 / 8)
        radius: Theme.wallpaperCardRadius

        Image {
            anchors.fill: parent
            source: Wallpapers.picture(root.wallpaper, Theme.dark)
            sourceSize.width: 480
            fillMode: Image.PreserveAspectCrop
            asynchronous: true
        }
    }
    Item { width: 1; height: Theme.wallpaperCardTextGap }
    Label {
        x: Theme.cardPadding
        width: parent.width - 2 * x
        text: root.text
        weight: 600
        elide: Text.ElideRight
        Accessible.ignored: true
    }
}
