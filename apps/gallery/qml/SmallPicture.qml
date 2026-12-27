import QtQuick
import Orla
import Orla.Files

// A picture that fills its place, with round corners. A small one of it is read in the background, and only while it is
// seen.
Item {
    id: root

    required property fileEntry entry
    property real radius: 0
    property real pictureScale: 1
    // Where there is no picture yet, or never.
    property color ground: Theme.fill
    property color ink: Theme.ink3
    readonly property bool failed: picture.status === Image.Error
    // One higher than wide also fills the width.
    readonly property int side: Math.ceil(Math.max(width, height) * Screen.devicePixelRatio * 4 / 3)

    RoundedClip {
        anchors.fill: parent
        radius: root.radius

        Rectangle {
            anchors.fill: parent
            color: root.ground
        }
        Icon {
            anchors.centerIn: parent
            visible: root.failed
            name: "image"
            iconColor: root.ink
        }
        Image {
            id: picture

            anchors.fill: parent
            asynchronous: true
            fillMode: Image.PreserveAspectCrop
            scale: root.pictureScale
            // In steps, so that a place that grows does not read it again and again.
            sourceSize: {
                const side = [128, 256, 512].find(one => one >= root.side) ?? 1024
                return Qt.size(side, side)
            }
            source: {
                const url = root.entry.url.toString()
                return url.startsWith("file:") ? "image://thumbnail/" + root.entry.modified.getTime() + "/" + encodeURIComponent(root.entry.path) : url
            }

            Behavior on scale {
                enabled: Theme.motionEnabled
                NumberAnimation {
                    duration: Theme.shotDuration
                    easing.type: Easing.BezierSpline
                    easing.bezierCurve: Theme.easingCurve
                }
            }
        }
    }
}
