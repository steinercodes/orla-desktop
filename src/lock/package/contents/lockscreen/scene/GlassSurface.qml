pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Effects
import Orla

// .lkg in design/orla-kit.css. The locker's window has nothing behind it, so the glass blurs the scene's own backdrop.
Item {
    id: root

    // The already blurred copy of the backdrop, which every glass of the scene shares.
    required property Item blurredBackdrop
    property real radius: Theme.lockCardRadius
    property color tint: Theme.lockGlass
    property bool shadow: true

    readonly property bool strongEdges: Theme.highContrast

    LayeredShadow {
        radius: root.radius
        layers: root.shadow && LockEffects.available ? [{ y: 8, blur: 28, color: Theme.lockShadow }] : []
    }

    Loader {
        anchors.fill: parent
        active: LockEffects.available && root.width > 0 && root.height > 0
        sourceComponent: Item {
            id: glass

            property point origin

            ShaderEffectSource {
                id: behind

                anchors.fill: parent
                visible: false
                sourceItem: root.blurredBackdrop
                sourceRect: Qt.rect(glass.origin.x, glass.origin.y, root.width, root.height)
            }
            Rectangle {
                id: shape

                anchors.fill: parent
                radius: root.radius
                visible: false
                layer.enabled: true
            }
            MultiEffect {
                anchors.fill: parent
                source: behind
                maskEnabled: true
                maskSource: shape
                maskThresholdMin: .5
                maskSpreadAtMin: 1
            }
            // Positions in the scene have no change signal, and nothing is drawn while the scene is still.
            Connections {
                target: glass.Window.window

                function onAfterAnimating() { glass.origin = root.mapToItem(root.blurredBackdrop, 0, 0) }
            }
        }
    }

    Rectangle {
        anchors.fill: parent
        radius: root.radius
        color: LockEffects.available ? root.tint : Theme.highContrast ? Theme.lockContrast : Theme.lockSolid

        Behavior on color {
            enabled: Theme.motionEnabled
            ColorTransition {}
        }
    }
    // Apart from the tint, which Qt would not draw below a translucent border.
    Rectangle {
        anchors.fill: parent
        radius: root.radius
        color: "transparent"
        border.width: root.strongEdges ? 2 : 1
        border.color: root.strongEdges ? Theme.lockInk : Qt.alpha(Theme.lockInk, .16)
    }
}
