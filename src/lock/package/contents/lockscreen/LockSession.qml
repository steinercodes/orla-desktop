import QtQuick

// The conversation with the system's authentication, without any appearance.
// It never decides: only the locker's own "succeeded", which comes from the process that talks to PAM, ends the lock.
Item {
    id: root

    // The object that kscreenlocker offers to its screens.
    property var authenticator: null

    // Shared by every monitor.
    property bool opened: false
    property string draft: ""

    readonly property bool asking: internal.asking
    readonly property bool checking: internal.checking
    readonly property bool delayed: internal.delayed
    readonly property bool secret: internal.secret
    readonly property bool canAnswer: !checking && !delayed
    readonly property string status: internal.delayed && internal.secondsLeft > 0
        ? qsTr("%1 Wait %2 s").arg(internal.firstSentence(internal.refusal())).arg(internal.secondsLeft)
        : internal.message || internal.questionText
    property bool rejected: false
    // Nothing was asked, and somebody still has to say that they want to enter.
    readonly property bool waiting: internal.waiting

    // For a login: at a lock, whoever opened the question already said it.
    property bool confirmsEntrance: false
    // The locker stops trying for good after a few failures that are less than two seconds apart.
    property int minimumFailureGap: 2100
    property int answerLifetime: 30000
    property int silenceLimit: 5000

    signal unlocked

    function open() {
        if (opened) {
            return
        }
        internal.message = ""
        internal.reset()
        opened = true
        internal.begin()
    }

    // Not while an answer is checked: leaving ends the process that enforces the delay after a wrong password.
    function close() {
        if (opened && canAnswer) {
            abandon()
        }
    }
    // Also then, for a login where the account is another one: greetd still waits for its own answer before it ends.
    function abandon() {
        gap.stop()
        opened = false
        draft = ""
        internal.message = ""
        internal.reset()
        authenticator.stopAuthenticating()
    }

    function submit() {
        if (opened && waiting) {
            unlocked()
            return
        }
        if (!opened || !canAnswer || (draft === "" && !(asking && !internal.isPassword))) {
            return
        }
        internal.checking = true
        internal.scheduleAnswer()
    }

    function explainRecovery() {
        internal.message = qsTr("Whoever manages this computer can set a new password")
    }

    onDraftChanged: {
        if (draft !== "") {
            if (canAnswer) {
                internal.message = ""
            }
            forget.restart()
        }
    }

    QtObject {
        id: internal

        property bool asking: false
        property bool checking: false
        property bool delayed: false
        property bool secret: true
        property bool answered: false
        property bool questionsAfterFirst: false
        property bool toldBySystem: false
        property bool waiting: false
        property string question: ""
        property string message: ""
        property int secondsLeft: 0
        property double lastFailure: 0

        // PAM's own wording for the password is replaced by the one of the design. Any other question is shown as it is.
        readonly property bool isPassword: secret && /^\s*(password|senha)\s*:?\s*$/i.test(question)
        readonly property string questionText: waiting ? qsTr("Good to see you") : question === "" || isPassword
            ? qsTr("Type your password") : question.replace(/\s*:?\s*$/, "")

        function reset() {
            asking = checking = delayed = answered = questionsAfterFirst = toldBySystem = waiting = false
            secret = true
            question = ""
            secondsLeft = 0
        }

        function begin() {
            root.authenticator.startAuthenticating()
        }

        function ask(text, isSecret) {
            questionsAfterFirst = questionsAfterFirst || answered
            question = text
            secret = isSecret
            asking = true
            if (message === silence.text) {
                message = ""
            }
            if (answered) {
                checking = false
                message = ""
            } else if (checking) {
                scheduleAnswer()
            }
        }

        // Never at once: kscreenlocker 6.8.4 loses an answer given while it announces the question.
        function scheduleAnswer() {
            gap.interval = Math.max(0, lastFailure + root.minimumFailureGap - Date.now())
            gap.restart()
        }

        function send() {
            if (!asking || !checking) {
                return
            }
            const answer = root.draft
            asking = false
            answered = true
            toldBySystem = false
            root.draft = ""
            root.authenticator.respond(answer)
        }

        function refusal() {
            return questionsAfterFirst ? qsTr("Wrong answer. Try again") : qsTr("Wrong password. Try again")
        }

        function firstSentence(text) {
            return text.slice(0, text.indexOf(".") + 1)
        }

        function tell(text) {
            if (text !== "") {
                message = text
                toldBySystem = true
            }
        }

        function reject() {
            if (!toldBySystem) {
                message = refusal()
            }
            root.rejected = true
            shake.restart()
        }

        function fail() {
            const hadAnswer = answered
            if (hadAnswer && !delayed) {
                reject()
            }
            reset()
            lastFailure = Date.now()
            if (!hadAnswer) {
                // Failing without an answer can mean that the process that talks to PAM is gone. The locker only starts
                // another one after a stop. There is no delay to skip here, because nothing was answered.
                root.authenticator.stopAuthenticating()
            } else if (root.opened) {
                begin()
            }
        }
    }

    Connections {
        target: root.authenticator

        function onPromptChanged() {
            if (root.opened && root.authenticator.prompt !== "") {
                internal.ask(root.authenticator.prompt, false)
            }
        }
        function onPromptForSecretChanged() {
            if (root.opened && root.authenticator.promptForSecret !== "") {
                internal.ask(root.authenticator.promptForSecret, true)
            }
        }
        function onInfoMessageChanged() { internal.tell(root.authenticator.infoMessage) }
        function onErrorMessageChanged() { internal.tell(root.authenticator.errorMessage) }
        // Kind 0 is the password. The others, such as a fingerprint, run beside it.
        function onLoginFailedDelayStarted(kind, source, microseconds) {
            if (kind === 0 && internal.answered) {
                internal.reject()
                internal.checking = false
                internal.delayed = true
                const seconds = Math.round(microseconds / 1000000)
                internal.secondsLeft = seconds > 3 ? seconds : 0
            }
        }
        function onFailed(kind) {
            if (kind === 0) {
                internal.fail()
            }
        }
        function onSucceeded() {
            if (root.confirmsEntrance && !internal.answered) {
                internal.waiting = true
            } else {
                root.unlocked()
            }
        }
    }

    // The locker's worker may still be loading, and then it ignores the request without an answer.
    Timer {
        interval: Math.max(300, internal.lastFailure + root.minimumFailureGap - Date.now())
        repeat: true
        running: root.opened && !internal.asking && !internal.answered && !internal.delayed && !internal.waiting
        onTriggered: internal.begin()
    }
    Timer {
        id: silence

        readonly property string text: qsTr("The authentication of the system did not answer. Trying again")

        interval: root.silenceLimit
        running: root.opened && !internal.asking && !internal.answered && !internal.delayed && !internal.waiting
        onTriggered: internal.message = internal.message || text
    }
    Timer {
        interval: 1000
        repeat: true
        running: internal.secondsLeft > 0
        onTriggered: internal.secondsLeft--
    }
    Timer {
        id: gap

        onTriggered: internal.send()
    }
    Timer {
        id: forget

        interval: root.answerLifetime
        onTriggered: {
            if (root.canAnswer) {
                root.draft = ""
            }
        }
    }
    Timer {
        id: shake

        interval: 440
        onTriggered: root.rejected = false
    }
}
