pragma ComponentBehavior: Bound
import QtQuick
import Orla
import Orla.Settings

// The wallpaper as it is now, and the five of the design. When each desktop has its own, for the one in front.
Column {
    id: root

    readonly property string desktop: Desktop.wallpaperPerDesktop ? Desks.list.find(one => one.current)?.id ?? "" : ""
    readonly property string current: Desktop.desktopWallpapers[desktop] ?? Desktop.wallpaper

    spacing: Theme.pageSpacing

    Item {
        width: root.width
        height: width * 7 / 16

        Rectangle {
            anchors.fill: parent
            anchors.margins: -1
            radius: Theme.wallpaperPreviewRadius + 1
            color: "transparent"
            border.width: 1
            border.color: Theme.controlLine
        }
        RoundedClip {
            anchors.fill: parent
            radius: Theme.wallpaperPreviewRadius

            Image {
                anchors.fill: parent
                source: Wallpapers.picture(root.current, Theme.dark)
                sourceSize.width: 1400
                fillMode: Image.PreserveAspectCrop
                asynchronous: true
            }
        }
    }
    CardGrid {
        width: root.width
        minimumWidth: Theme.wallpaperCardMinimumWidth
        spacing: Theme.wallpaperCardSpacing
        Accessible.name: qsTr("Wallpaper")

        Repeater {
            model: Wallpapers.ids

            WallpaperCard {
                required property string modelData

                wallpaper: modelData
                checked: root.current === modelData
                onClicked: {
                    if (root.desktop !== "") {
                        Desktop.setDesktopWallpaper(root.desktop, modelData)
                    } else {
                        Desktop.wallpaper = modelData
                    }
                }
            }
        }
    }
}
