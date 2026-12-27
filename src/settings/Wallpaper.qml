pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Effects
import Orla
import Orla.Settings

// The wallpaper, changing smoothly from one to the other: .wall of design/orla-kit.css, with wallFx and wallDim of
// design/Main.dc.html. Only the one that is shown stays in memory.
Rectangle {
    id: root

    required property string wallpaper
    // As the preferences of the same names.
    property string fit: "cover"
    property int blur: 0
    property int dim: 0
    readonly property url source: Wallpapers.picture(wallpaper, Theme.dark)
    property Picture front: first

    function change() {
        // The one that would get the next picture may still be seen under the other.
        appear.complete()
        const back = front === first ? second : first
        back.source = root.source
        root.reveal(back)
    }
    // Only once the new one is ready, so that the desktop never goes dark in between.
    function reveal(picture) {
        if (picture !== front && picture.status === Image.Ready) {
            const before = front
            front = picture
            picture.z = 1
            before.z = 0
            picture.opacity = 0
            appear.target = picture
            appear.before = before
            appear.restart()
        }
    }

    color: Theme.wallpaperBase
    clip: blur > 0
    Accessible.ignored: true
    onSourceChanged: change()
    onBlurChanged: softened.active = softened.active || blur > 0
    Component.onCompleted: first.source = root.source

    component Picture: Image {
        readonly property bool repeats: root.fit === "tile"
        // An image that repeats is drawn at the size of the pixels of the screen, and reduced.
        readonly property real pixels: repeats ? Screen.devicePixelRatio : 1

        anchors.centerIn: parent
        width: root.fit === "center" ? Theme.wallpaperCenterWidth : parent.width * pixels
        height: root.fit === "center" ? width * implicitHeight / Math.max(1, implicitWidth) : parent.height * pixels
        scale: 1 / pixels
        // 0 is the whole image.
        sourceSize.width: repeats ? Theme.wallpaperTileWidth * pixels : 0
        asynchronous: true
        cache: false
        fillMode: repeats ? Image.Tile : root.fit === "cover" ? Image.PreserveAspectCrop : Image.PreserveAspectFit
        smooth: true
        mipmap: !repeats
        onStatusChanged: root.reveal(this)
    }

    Item {
        id: pictures

        anchors.fill: parent
        visible: root.blur === 0

        // Behind an image that does not cover everything.
        Rectangle {
            anchors.fill: parent
            color: root.color
        }
        Picture { id: first }
        Picture { id: second }
    }
    // Made at the first use, and then kept: Qt 6.12 does not free all the memory of a destroyed one.
    Loader {
        id: softened

        anchors.fill: parent
        active: false

        sourceComponent: MultiEffect {
            visible: root.blur > 0
            source: pictures
            scale: Theme.wallpaperBlurScale
            autoPaddingEnabled: false
            blurEnabled: true
            // Measured: with these two, 1 is the blur(40px) of a browser, and the rest is almost in proportion.
            blurMax: 64
            blurMultiplier: 1
            blur: root.blur / 40
        }
    }
    Rectangle {
        anchors.fill: parent
        visible: root.dim > 0
        color: Theme.wallpaperShade
        opacity: root.dim / 100
    }
    NumberAnimation {
        id: appear

        property Picture before: null

        property: "opacity"
        to: 1
        duration: Theme.wallpaperDuration
        easing.type: Easing.BezierSpline
        easing.bezierCurve: Theme.standardCurve
        onFinished: {
            if (before && before !== root.front) {
                before.source = ""
            }
        }
    }
}
