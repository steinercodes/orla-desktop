import QtQuick
import QtQuick.Shapes
import Orla
import Orla.Settings

// The name of the system over the wallpaper.
RoundedClip {
    implicitHeight: Theme.bannerHeight
    radius: Theme.bannerRadius

    Image {
        anchors.fill: parent
        source: Wallpapers.picture(Desktop.wallpaper, Theme.dark)
        sourceSize.width: 1400
        fillMode: Image.PreserveAspectCrop
        asynchronous: true
    }
    Rectangle {
        anchors.fill: parent
        color: Theme.bannerShade
    }
    Column {
        x: Theme.bannerPadding
        y: parent.height - height - Theme.bannerBottomPadding
        width: parent.width - 2 * x

        // The two waves of the markup: 66 x 42 for a drawing of 64 x 40.
        Shape {
            width: 66
            height: 42
            preferredRendererType: Theme.shapeRenderer

            ShapePath {
                scale: Qt.size(66 / 64, 66 / 64)
                strokeColor: "#ffffff"
                strokeWidth: 5 * 66 / 64
                fillColor: "transparent"
                capStyle: ShapePath.RoundCap

                PathSvg { path: "M7 13c8.3-7.7 16.7-7.7 25 0s16.7 7.7 25 0M7 28c8.3-7.7 16.7-7.7 25 0s16.7 7.7 25 0" }
            }
        }
        Item { width: 1; height: Theme.bannerNameGap }
        Label {
            text: qsTr("Orla %1").arg(System.version)
            size: Theme.bannerNameSize
            weight: 700
            letterSpacing: -.03
            leading: 1.1
            color: "#ffffff"
        }
        Label {
            width: parent.width
            text: qsTr("A place to work between the land and the sea")
            color: "#ffffff"
            wrapMode: Text.Wrap
        }
    }
}
