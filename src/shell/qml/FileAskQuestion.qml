// Before something of the desktop or of the trash is gone for good, and what else only needs a yes.
Question {
    id: root

    property var subject: null

    // { title, text, confirmation, danger, run }, as the ones of Errands.qml. Nothing when it is null.
    function ask(what) {
        if (what !== null) {
            subject = what
            title = what.title
            text = what.text
            confirmation = what.confirmation
            danger = what.danger ?? false
            asks = true
            renewed()
        }
    }

    onAccepted: {
        asks = false
        subject.run()
    }
    onRefused: asks = false
}
