pragma Singleton
import QtQml

// What to say about accounts.
QtObject {
    function entrance(value) {
        switch (value) {
        case Accounts.WithoutPassword:
            return qsTr("Enters without a password")
        case Accounts.ChoosesPassword:
            return qsTr("Chooses a password on the next entrance")
        case Accounts.Closed:
            return qsTr("Cannot enter: it has no password yet, or was closed")
        default:
            return qsTr("Enters with a password")
        }
    }
    function problem(value) {
        switch (value) {
        case Accounts.NotAllowed:
            return qsTr("Nothing changed: the system asks for somebody who manages this computer")
        case Accounts.CreatedWithoutPassword:
            return qsTr("The account was created, but it still has no password. Create one to use it")
        default:
            return qsTr("The system did not accept the change")
        }
    }
    function passwordResult(value) {
        switch (value) {
        case PasswordChange.Changed:
            return qsTr("Password changed")
        case PasswordChange.WrongPassword:
            return qsTr("The current password is not right. Nothing changed")
        case PasswordChange.TooShort:
            return qsTr("The new password is too short for this computer. Nothing changed")
        case PasswordChange.TooSimple:
            return qsTr("The new password is too easy to guess. Nothing changed")
        case PasswordChange.TheSame:
            return qsTr("The new password is too much like one that you already used. Nothing changed")
        case PasswordChange.TooSoon:
            return qsTr("You changed the password a short time ago. This computer asks you to wait")
        default:
            return qsTr("The system did not change the password")
        }
    }
}
