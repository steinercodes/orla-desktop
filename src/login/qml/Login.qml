pragma Singleton
import QtQml
import Orla.Login
import Orla.Services

// Who enters, and where to. One for every monitor.
QtObject {
    id: root

    readonly property var accounts: Accounts.others.filter(account => account.entrance !== Accounts.Closed)
    property int index: 0
    readonly property var account: accounts[index] ?? null
    // Nobody told who uses this computer, so each person types it.
    property bool asksName: false
    property string session: choices.sessionOf("")
    // The session waits for this program to end.
    property bool entering: false

    property LoginChoices choices: LoginChoices {}
    property LoginConversation conversation: LoginConversation {
        user: root.account?.login ?? ""
        nameQuestion: root.asksName ? qsTr("Type the name of your account") : ""
        onEntered: {
            root.choices.remember(name, root.session)
            Qt.quit()
        }
        refusal: qsTr("The session did not begin. Choose another one, or try again")
        onRefused: root.entering = false
        // Whoever keeps this program opens another one.
        onBroken: Qt.exit(1)
    }

    function choose(login) {
        index = Math.max(0, accounts.findIndex(account => account.login === login))
    }
    function enter() {
        if (entering) {
            return
        }
        entering = true
        conversation.enter(choices.commandOf(session), choices.environmentOf(session))
    }

    // A computer always lists its accounts, unless its service is missing or broken.
    property Timer patience: Timer {
        interval: 5000
        running: root.accounts.length === 0
        onTriggered: root.asksName = true
    }

    onAccountChanged: session = choices.sessionOf(account?.login ?? "")
    // The list comes later than this program, and an account may be created in the meantime.
    onAccountsChanged: {
        if (!conversation.user || !accounts.some(account => account.login === conversation.user)) {
            choose(choices.lastUser)
        } else {
            choose(conversation.user)
        }
    }
}
