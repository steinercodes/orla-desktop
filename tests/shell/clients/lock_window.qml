import QtQuick
import QtQuick.Window

// The lock screen of Orla in an ordinary window: it locks nothing, and its authentication is invented. The real one comes
// from the compositor, and asks PAM.
// Usage: qml lock_window.qml -- LOCK_SCREEN PREFERENCES, with the preferences as JSON.
Window {
    id: root

    readonly property var given: Qt.application.arguments.slice(-2)
    // As kscreenlocker names what it gives to its screens.
    property var config: JSON.parse(given[1])
    property string kscreenlocker_userName: "Visitante Silva"
    property QtObject authenticator: QtObject {
        id: system

        readonly property string password: "orla-teste"
        property string prompt: ""
        property string promptForSecret: ""
        property string infoMessage: ""
        property string errorMessage: ""

        signal failed(int kind, var source)
        signal loginFailedDelayStarted(int kind, var source, int microseconds)
        signal succeeded()

        function ask() {
            promptForSecret = "Password: "
            promptForSecretChanged()
        }
        function startAuthenticating() { Qt.callLater(ask) }
        function stopAuthenticating() { promptForSecret = "" }
        function respond(answer) {
            if (answer === password) {
                succeeded()
            } else {
                failed(0, null)
                Qt.callLater(ask)
            }
        }
    }

    title: "Lock"
    visibility: Window.FullScreen
    visible: true
    color: "black"

    Loader {
        anchors.fill: parent
        focus: true
        source: "file://" + root.given[0]
    }
}
