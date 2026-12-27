pragma ComponentBehavior: Bound
import QtQuick
import Orla.Login
import Orla.Surfaces

// The login on one monitor.
Window {
    id: root

    required property string output
    required property bool first
    required property var told
    required property var preferences

    title: qsTr("Login")
    color: "black"
    flags: Qt.FramelessWindowHint
    visible: surface.ready

    LayerSurface {
        id: surface

        window: root
        output: root.output
        role: "login"
        layer: LayerSurface.Overlay
        edges: Qt.TopEdge | Qt.BottomEdge | Qt.LeftEdge | Qt.RightEdge
        keyboard: root.first ? LayerSurface.Keyboard.Always : LayerSurface.Keyboard.OnDemand
    }
    Loader {
        id: scene

        anchors.fill: parent
        focus: true
        Component.onCompleted: setSource("qrc:/orla/lockscreen/LoginScreen.qml", {
            login: Login, told: root.told, preferences: root.preferences, first: root.first
        })
        onStatusChanged: {
            if (status === Loader.Error) {
                Qt.exit(1)
            }
        }
    }
}
