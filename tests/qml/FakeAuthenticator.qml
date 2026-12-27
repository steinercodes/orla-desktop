import QtQuick

// Test stand-in with the members of kscreenlocker's "authenticator" that the lock screen uses.
QtObject {
    property string prompt: ""
    property string promptForSecret: ""
    property string infoMessage: ""
    property string errorMessage: ""
    property int starts: 0
    property int stops: 0
    property var answers: []
    property bool questionOpen: false

    signal failed(int kind, var source)
    signal loginFailedDelayStarted(int kind, var source, int microseconds)
    signal succeeded

    function startAuthenticating() { starts++ }
    function stopAuthenticating() { stops++; prompt = ""; promptForSecret = ""; questionOpen = false }
    function respond(answer) {
        if (questionOpen) {
            questionOpen = false
            answers = answers.concat([answer])
        }
    }

    // The real object announces every question, even when its text is the same as the last one. As in kscreenlocker
    // 6.8.4, the question only opens after the announcement: an answer given during it is lost.
    function ask(text, secret) {
        questionOpen = false
        if (secret) {
            promptForSecret = text
            promptForSecretChanged()
        } else {
            prompt = text
            promptChanged()
        }
        questionOpen = true
    }
    function tell(text) { infoMessage = text; infoMessageChanged() }
    function complain(text) { errorMessage = text; errorMessageChanged() }
}
