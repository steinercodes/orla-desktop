pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Effects
import Orla

// White text over the wallpaper, with the text shadows of the .lk styles in design/orla-kit.css.
Item {
    id: root

    property alias text: words.text
    property alias size: words.size
    property alias weight: words.weight
    property alias leading: words.leading
    property alias letterSpacing: words.letterSpacing
    property alias tabularDigits: words.tabularDigits
    property alias color: words.color
    property alias underline: words.underline
    property alias elide: words.elide
    property alias wrapMode: words.wrapMode
    property alias horizontalAlignment: words.horizontalAlignment
    readonly property alias truncated: words.truncated
    property real shadowOpacity: 0
    property real shadowSize: 0
    property real shadowOffset: 1

    implicitWidth: words.implicitWidth
    implicitHeight: words.implicitHeight

    // Below the text and apart from it: an effect on the text itself would soften the letters.
    Loader {
        anchors.fill: parent
        active: root.shadowSize > 0 && LockEffects.available
        sourceComponent: MultiEffect {
            source: words
            opacity: root.shadowOpacity
            colorization: 1
            colorizationColor: Theme.lockTextShade
            blurEnabled: true
            blurMax: 32
            // A CSS blur of n pixels is a deviation of n / 2.
            blur: Math.min(1, 1.225 * root.shadowSize / blurMax)
            transform: Translate { y: root.shadowOffset }
        }
    }
    Label {
        id: words

        anchors.fill: parent
        color: Theme.lockInk
        Accessible.ignored: true
    }
}
