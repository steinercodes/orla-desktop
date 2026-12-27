import QtQuick

// A plain program of the session. Writes every key and click that reaches it.
Window {
    width: 700
    height: 500
    visible: true
    visibility: Qt.application.arguments.includes("fullscreen") ? Window.FullScreen : Window.Windowed
    color: "#ff0000"

    Item {
        anchors.fill: parent
        focus: true
        Keys.onPressed: event => console.log("KEY", event.key)
        Component.onCompleted: console.log("READY")

        MouseArea {
            anchors.fill: parent
            onPressed: console.log("CLICK")
        }
    }
}
