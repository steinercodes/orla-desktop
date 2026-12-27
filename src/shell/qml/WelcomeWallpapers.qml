pragma ComponentBehavior: Bound
import QtQuick
import Orla
import Orla.Settings
import Orla.Shell

// The wallpaper, in a small picture of the desktop as it is going to be.
WelcomePage {
    id: root

    readonly property string used: Wallpapers.ofDesktop(Shell.currentDesktop)

    title: qsTr("What do you want to see from here?")
    note: qsTr("Each landscape has a version for the day and one for the night.")

    Item {
        // On a low monitor it leaves room for the choices.
        width: parent.width
        height: Math.round(Math.max(Theme.welcomePictureLeast, Math.min(width * Theme.welcomePictureWidth * 10 / 16,
            Theme.welcomePictureMost * 10 / 16, root.contentRoom - cards.height - Theme.pageSpacing)))

        Item {
            anchors.horizontalCenter: parent.horizontalCenter
            width: Math.round(height * 16 / 10)
            height: parent.height

            LayeredShadow {
                radius: Theme.pictureRadius
                layers: Theme.shadow2
            }
            RoundedClip {
                anchors.fill: parent
                radius: Theme.pictureRadius

                StyleMiniature {
                    anchors.fill: parent
                    wallpaper: root.used
                    arrangement: Desktop.arrangement
                    windowRadius: Appearance.windowRadius
                }
            }
        }
    }
    CardGrid {
        id: cards

        width: parent.width
        minimumWidth: Theme.wallpaperCardMinimumWidth
        spacing: Theme.wallpaperCardSpacing
        Accessible.name: qsTr("Wallpaper")

        Repeater {
            model: Wallpapers.ids

            WallpaperCard {
                required property string modelData

                wallpaper: modelData
                checked: root.used === modelData
                onClicked: {
                    if (Desktop.wallpaperPerDesktop) {
                        Desktop.setDesktopWallpaper(Shell.currentDesktop, modelData)
                    } else {
                        Desktop.wallpaper = modelData
                    }
                }
            }
        }
    }
}
