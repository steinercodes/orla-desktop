import QtQuick
import "file:///orla/tests/session-lock/package/contents/lockscreen"
import "file:///orla/tests/session-lock/package/contents/lockscreen/scene"

// The designed scene with the invented content of the reference captures. Test data only.
FocusScope {
    property bool locked: false
    property bool viewVisible: false

    focus: true
    Component.onCompleted: SharedLockSession.authenticator = authenticator

    LockScene {
        anchors.fill: parent
        focus: true
        session: SharedLockSession
        userName: kscreenlocker_userName
        preferences: config
        now: new Date(2026, 11, 22, 9, 41)
        indicators: [{ symbol: "wifi", name: "Wi-Fi" }, { symbol: "bt", name: "Bluetooth" }, { text: "100%", name: "Bateria" }]
        accounts: [{ name: "Convidado", symbol: "fShell", color: "#8f6200" }]
        powerActions: [{ text: "Suspender", symbol: "moon", run: () => {} }]
        cards: [
            { title: "Bem-vindo ao Orla", body: "Pressione Ctrl + K para procurar aplicativos e arquivos", moment: "agora",
              picture: "/orla/design/img/notes.svg" },
            { title: "Natal", body: "Sexta-feira, 25 de dezembro", symbol: "calendar" }
        ]
    }
    Connections {
        target: SharedLockSession

        function onUnlocked() { Qt.quit() }
    }
}
