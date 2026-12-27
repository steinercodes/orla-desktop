pragma ComponentBehavior: Bound
import QtQuick
import QtMultimedia
import Orla

// What plays: the waves of a song, or the picture of a video. It is dark in both themes.
Item {
    id: root

    // Of the corners above. The ones below are of the bar.
    required property real radius

    property bool waits: Player.loading
    readonly property bool isEmpty: Player.track.url.toString() === ""

    // The place is one of the window.
    signal menuWanted(x: real, y: real, byKeyboard: bool)

    clip: true
    Accessible.role: Accessible.Graphic
    Accessible.name: Player.film ? qsTr("Video %1").arg(Player.track.title) : qsTr("Waves that follow the music")

    Rectangle {
        id: ground

        anchors.fill: parent
        color: Theme.mediaGround
        layer.enabled: root.radius > 0 && GraphicsInfo.api !== GraphicsInfo.Software
        layer.effect: ShaderEffect {
            readonly property real radius: root.radius
            readonly property vector2d extent: Qt.vector2d(ground.width, ground.height)
            readonly property real pixel: 1 / Screen.devicePixelRatio

            fragmentShader: "shaders/round_top.frag.qsb"
        }

        Waves {
            visible: !Player.film
            anchors.fill: parent
            song: Player.track.title
            ceiling: words.y + words.height
            moves: Player.playing
        }
        // Only with a video: the library that plays them takes a while to look at the graphics card, and nobody who
        // opens the window waits for that.
        Loader {
            anchors.fill: parent
            active: Player.film
            sourceComponent: VideoOutput {
                // All of it, in its own form. What is left shows the ground.
                fillMode: VideoOutput.PreserveAspectFit
                Component.onCompleted: Player.screen = videoSink
                Component.onDestruction: Player.screen = null
            }
        }
    }
    TapHandler {
        onDoubleTapped: Player.toggle()
    }
    TapHandler {
        acceptedButtons: Qt.RightButton
        onTapped: point => {
            const place = root.mapToItem(null, point.position)
            root.menuWanted(place.x, place.y, false)
        }
    }
    TapHandler {
        acceptedDevices: PointerDevice.TouchScreen
        onLongPressed: {
            const place = root.mapToItem(null, point.position)
            root.menuWanted(place.x, place.y, false)
        }
    }
    Column {
        id: words

        visible: !Player.film
        x: Theme.mediaPadding
        y: Theme.mediaTitleTop
        width: parent.width - 2 * x
        spacing: Theme.mediaByTop

        Label {
            width: parent.width
            text: root.isEmpty ? qsTr("Nothing playing") : Player.track.title
            size: Theme.mediaTitleSize
            weight: 650
            leading: Theme.mediaTitleLeading
            letterSpacing: Theme.mediaTitleSpacing
            color: Theme.mediaInk
            elide: Text.ElideRight
            Accessible.role: Accessible.Heading
        }
        Label {
            width: parent.width
            text: Player.track.by
            color: Theme.mediaInk
            opacity: Theme.mediaByOpacity
            elide: Text.ElideRight
        }
    }
    Label {
        visible: root.waits
        x: Theme.mediaPadding
        y: parent.height - height - Theme.mediaWaitBottom
        text: Player.film ? qsTr("Preparing the video…") : qsTr("Preparing the sound…")
        weight: 550
        color: Theme.mediaInk
        Accessible.role: Accessible.AlertMessage
    }
    StartButton {
        visible: !root.isEmpty && !Player.playing && !root.waits
        anchors.centerIn: parent
        onClicked: Player.play()
    }
}
