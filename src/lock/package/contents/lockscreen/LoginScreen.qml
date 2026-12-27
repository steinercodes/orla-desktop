import QtQuick
import "scene"

// The login screen of one monitor, with the scene of the lock (src/login). The objects come from that program.
FocusScope {
    id: root

    required property var login // Login.qml of src/login.
    required property var told // What it shows around the question.
    required property var preferences
    // Of all the monitors, the one that conducts the conversation that they share.
    required property bool first

    readonly property LockSession session: SharedLockSession

    focus: true

    Component.onCompleted: {
        session.authenticator = login.conversation
        // greetd only answers after PAM waited, and never loses an answer.
        session.minimumFailureGap = 0
        // An account without a password never enters because the computer was turned on.
        session.confirmsEntrance = true
        begin()
    }

    Connections {
        target: root.first ? root.login : null

        // The accounts come after this program, and one of them may be removed. What was asked was for the one before.
        function onAccountChanged() {
            root.session.abandon()
            root.begin()
        }
        function onAsksNameChanged() { root.begin() }
    }
    Connections {
        target: root.first ? root.session : null

        function onUnlocked() { root.login.enter() }
    }

    LockScene {
        anchors.fill: parent
        focus: true
        session: root.session
        userName: root.login.account?.name ?? ""
        portrait: ({ symbol: root.login.account ? "" : "users", picture: root.login.account?.picture ?? "", accent: "mare" })
        preferences: root.preferences
        contentSource: ""
        told: root.told
        accounts: root.login.entering ? [] : root.login.accounts.filter(account => account.login !== root.login.account?.login)
        sessions: root.login.choices.sessions
        chosenSession: root.login.session
        notice: root.login.entering ? qsTr("Opening your session…") : ""
        onSessionChosen: id => root.login.session = id
        onAccountChosen: account => root.change(account)
    }

    // The question is there at once: whoever is at this screen wants to enter.
    function begin() {
        if (login.account || login.asksName) {
            session.open()
        }
    }
    // Not while an answer is checked, which is of the other person.
    function change(account) {
        if (session.canAnswer) {
            login.choose(account.login)
            session.open()
        }
    }
}
