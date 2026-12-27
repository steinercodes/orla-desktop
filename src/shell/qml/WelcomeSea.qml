import QtQuick
import Orla

// The sky and the waves of the welcome, or the part of them that this item covers.
Item {
    id: root

    required property WelcomeTide tide
    // Where this part begins in the scene.
    property point corner: Qt.point(0, 0)
    property real blur: 0
    readonly property bool drawn: GraphicsInfo.api !== GraphicsInfo.Software

    // Without shaders there is only a color.
    Rectangle {
        anchors.fill: parent
        visible: !root.drawn
        opacity: root.tide.air
        color: Theme.dark ? Theme.mediaGround : root.tide.tone
    }
    ShaderEffect {
        readonly property real phase: root.tide.phase
        readonly property vector2d scene: Qt.vector2d(root.tide.scene.width, root.tide.scene.height)
        readonly property vector2d corner: Qt.vector2d(root.corner.x, root.corner.y)
        readonly property vector2d part: Qt.vector2d(width, height)
        readonly property vector2d sun: Qt.vector2d(root.tide.sun.x, root.tide.sun.y)
        readonly property real level: root.tide.level
        readonly property real air: root.tide.air
        readonly property real night: root.tide.night
        readonly property real blur: root.blur
        readonly property real pixel: 1 / (Screen.devicePixelRatio * root.tide.detail)
        readonly property color tone: root.tide.tone
        readonly property color bright: root.tide.bright
        readonly property color ground: Theme.mediaGround
        readonly property color warm: Theme.welcomeSun

        anchors.fill: parent
        visible: root.drawn
        fragmentShader: Qt.resolvedUrl("../shaders/sea.frag.qsb")
        layer.enabled: root.tide.detail < 1 || root.blur > 0
        layer.smooth: true
        // Behind glass there is nothing small to see.
        layer.textureSize: {
            const pixels = Screen.devicePixelRatio * root.tide.detail * (root.blur > 0 ? .25 : 1)
            return Qt.size(Math.max(1, Math.ceil(width * pixels)), Math.max(1, Math.ceil(height * pixels)))
        }
    }
}
