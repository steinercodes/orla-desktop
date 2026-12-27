import QtQml
import Orla.Services

// What polkit asks when a program wants to change the computer. PAM of the system knows the password, and not Orla.
Question {
    id: root

    property string request: Permissions.message
    property string program: Permissions.program
    property string command: Permissions.command
    property string account: Permissions.account
    property string other: Permissions.otherAccount
    property string prompt: Permissions.prompt
    property string news: Permissions.news
    property bool wrong: Permissions.wrong
    readonly property Connections source: Connections {
        target: Permissions
        function onAsked() { root.renewed() }
    }

    asks: Permissions.asking
    title: qsTr("Allow this change?")
    text: request
    hint: news
    facts: [
        { name: qsTr("Program"), value: program },
        { name: qsTr("Command"), value: command },
        { name: qsTr("Account"), value: account }
    ].filter(fact => fact.value !== "")
    // A finger on a reader, for example, is an answer without anything to write.
    confirmation: writes ? qsTr("Allow") : ""
    writes: Permissions.writing
    secret: Permissions.secret
    checking: Permissions.checking
    label: prompt !== "" ? prompt : qsTr("Password of %1").arg(account)
    problem: wrong ? qsTr("This password is not right. Try again") : ""
    longest: 512
    alternative: other !== "" ? qsTr("Use the account of %1").arg(other) : ""
    onAccepted: text => Permissions.answer(text)
    onRefused: Permissions.refuse()
    onDiverted: Permissions.useOtherAccount()

    function check(written) {
        return written === "" ? (prompt !== "" ? qsTr("Write something") : qsTr("Write the password")) : ""
    }
}
