import QtQuick
import Orla
import Orla.Settings

// The small picture of the desktop as it is now: .mini of design/orla-kit.css, with the shadow of the settings.
Item {
    id: root

    // Of the desktop in front, when each has its own.
    readonly property string wallpaper: Wallpapers.ofDesktop(Desks.list.find(desktop => desktop.current)?.id ?? "")

    implicitHeight: width * 10 / 16

    LayeredShadow {
        radius: Theme.pictureRadius
        layers: Theme.shadow2
    }
    RoundedClip {
        anchors.fill: parent
        radius: Theme.pictureRadius

        StyleMiniature {
            anchors.fill: parent
            wallpaper: root.wallpaper
            arrangement: Desktop.arrangement
            windowRadius: Appearance.windowRadius
        }
    }
}
