import QtQuick
import Orla

// The waves that follow the music: draw() of design/Midia.dc.html. Still while nothing plays, and for who wants no
// movement.
Rectangle {
    id: root

    // What always gives the same colors to the same song.
    required property string song
    // From here to the top there is a text.
    required property real ceiling
    required property bool moves

    // With these numbers, each of the four songs of the prototype has the ones that it has there.
    readonly property int number: Array.from(song).reduce((sum, letter) => (sum * 114 + letter.codePointAt(0)) % 65521, 0)
    readonly property list<color> colors: Theme.waveColors[number % Theme.waveColors.length]

    color: colors[0]

    ShaderEffect {
        readonly property real phase: Player.spectrum.phase
        readonly property vector4d strength: Theme.motionEnabled ? Player.spectrum.strength : Qt.vector4d(0, 0, 0, 0)
        readonly property vector2d extent: Qt.vector2d(width, height)
        readonly property color ground: root.colors[0]
        readonly property color back: root.colors[1]
        readonly property color middle: root.colors[2]
        readonly property color near: root.colors[3]
        readonly property color front: root.colors[4]
        readonly property real ceiling: root.ceiling
        readonly property real pixel: 1 / Screen.devicePixelRatio

        anchors.fill: parent
        visible: GraphicsInfo.api !== GraphicsInfo.Software
        fragmentShader: "shaders/waves.frag.qsb"
    }
    FrameAnimation {
        running: root.moves && root.visible && Theme.motionEnabled
        onTriggered: Player.spectrum.advance(frameTime)
    }
}
