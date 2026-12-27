import QtQuick

// The contract with kscreenlocker, which creates one of these on every monitor and writes "locked" and "viewVisible".
// The objects "authenticator", "config" and "kscreenlocker_userName" are given by it.
// Only imports QtQuick, so that a problem in anything else can still be handled here.
FocusScope {
    id: root

    property bool locked: false
    property bool viewVisible: false
    // Only after the language, because it already has texts.
    property LockSession conversation: null

    // qmllint disable unqualified
    readonly property var system: authenticator
    readonly property var preferences: config
    readonly property string userName: kscreenlocker_userName
    // qmllint enable unqualified

    focus: true

    Component.onCompleted: {
        // Without it, the texts stay in English.
        language.source = "Language.qml"
        conversation = SharedLockSession
        conversation.authenticator = system
        scene.setSource("scene/LockScene.qml", {
            session: conversation,
            preferences: preferences,
            userName: userName
        })
    }

    Loader { id: language }
    Loader {
        id: scene

        anchors.fill: parent
        focus: true
        onStatusChanged: {
            // Our own plain screen comes first. The one of the locker needs packages that it does not declare.
            if (status === Loader.Error) {
                setSource("PlainLockScreen.qml", { session: root.conversation })
            }
        }
    }

    Connections {
        target: root.conversation

        // The locker refuses to end unless its own authentication succeeded.
        function onUnlocked() { Qt.quit() }
    }
}
