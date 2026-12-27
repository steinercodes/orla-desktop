import QtQuick
import QtQuick.Effects
import Orla

// .lkw and .lks in design/orla-kit.css: the wallpaper, as the person chose it behind the clock, and blurred behind the
// question.
Item {
    id: root

    required property url wallpaper
    property real blur: 0 // Pixels.
    property bool focused: false

    clip: true

    Rectangle {
        anchors.fill: parent
        // With high contrast there is no picture at all.
        color: Theme.highContrast ? Theme.lockContrast : Theme.wallpaperBase
    }

    Image {
        id: picture

        readonly property real grown: root.focused ? 1.06 : 1

        anchors.fill: parent
        anchors.margins: -30
        source: Theme.highContrast ? "" : root.wallpaper
        sourceSize: Qt.size(width, height)
        fillMode: Image.PreserveAspectCrop
        scale: grown
        visible: !LockEffects.available

        Behavior on scale {
            NumberAnimation {
                duration: Theme.motionEnabled ? 700 : 0
                easing.type: Easing.BezierSpline
                easing.bezierCurve: Theme.easingCurve
            }
        }
    }
    MultiEffect {
        anchors.fill: picture
        source: picture
        scale: picture.scale
        visible: LockEffects.available
        autoPaddingEnabled: false
        blurEnabled: blur > 0
        // As in src/settings/Wallpaper.qml: 1 is the blur(40px) of a browser.
        blurMax: 64
        blurMultiplier: 1
        blur: (root.focused ? 26 : root.blur) / 40

        Behavior on blur {
            NumberAnimation { duration: Theme.motionEnabled ? 500 : 0 }
        }
    }

    Rectangle {
        anchors.fill: parent
        visible: !Theme.highContrast
        opacity: root.focused ? 0 : 1
        gradient: Gradient {
            GradientStop { position: 0; color: root.scrim(.42) }
            GradientStop { position: .34; color: root.scrim(.12) }
            GradientStop { position: .62; color: root.scrim(.16) }
            GradientStop { position: 1; color: root.scrim(.5) }
        }

        Behavior on opacity {
            NumberAnimation { duration: Theme.motionEnabled ? 450 : 0 }
        }
    }
    Rectangle {
        anchors.fill: parent
        visible: !Theme.highContrast
        opacity: root.focused ? 1 : 0
        // A sharp picture needs more shade than a blurred one for the text to be readable.
        color: Qt.alpha(Theme.lockQuestionShade, LockEffects.available ? .5 : .72)

        Behavior on opacity {
            NumberAnimation { duration: Theme.motionEnabled ? 450 : 0 }
        }
    }

    function scrim(alpha: real): color {
        return Qt.alpha(Theme.lockShade, alpha)
    }
}
