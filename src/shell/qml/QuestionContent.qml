import QtQuick
import QtQuick.Layouts
import Orla
import Orla.Files

// The dialog of design/Main.dc.html with a question for the person.
FocusScope {
    id: root

    required property Question question

    // It may appear while the person writes somewhere else, and that Enter is not an answer to it.
    readonly property int unreadTime: 600
    readonly property bool isRead: !unread.running

    // For the next question. Nothing of the last one stays.
    function begin() {
        unread.restart()
        field.clear()
        field.error = Qt.binding(() => root.question.problem)
        // A list to choose from comes before the buttons.
        const chooser = choice.item as ApplicationChoice
        if (chooser !== null) {
            chooser.begin()
            return
        }
        const first = question.writes ? field : body.firstButton
        first.forceActiveFocus(Qt.TabFocusReason)
    }
    function agree() {
        if (question.writes) {
            send()
        } else if (isRead && question.ready) {
            question.accepted("")
        }
    }
    function send() {
        const written = field.text
        if (question.checking) {
            return
        }
        const wrong = question.check(written)
        if (wrong !== "") {
            field.error = wrong
        } else {
            field.clear()
            question.accepted(written)
        }
    }

    implicitWidth: Theme.dialogWidth
    implicitHeight: body.implicitHeight + 2 * Theme.dialogPadding
    Accessible.role: Accessible.Dialog
    Accessible.name: body.title
    Keys.onEscapePressed: question.refused()

    Timer {
        id: unread

        interval: root.unreadTime
    }
    // A click between two controls is not one outside of the question.
    MouseArea { anchors.fill: parent }
    DialogCard { anchors.fill: parent }
    DialogBody {
        id: body

        x: Theme.dialogPadding
        y: Theme.dialogPadding
        width: parent.width - 2 * x
        title: root.question.title
        text: root.question.text
        facts: root.question.facts
        code: root.question.code
        confirmation: root.question.checking ? qsTr("Checking…") : root.question.confirmation
        ready: !root.question.checking && root.question.ready
        picture: root.question.picture
        alternative: root.question.alternative
        refusal: root.question.refusal
        asks: root.question.writes || root.question.hint !== "" || root.question.choice !== null
        danger: root.question.danger
        cautious: root.question.cautious
        onCanceled: root.question.refused()
        onConfirmed: root.agree()
        onDiverted: root.question.diverted()

        Label {
            Layout.fillWidth: true
            visible: root.question.hint !== ""
            text: root.question.hint
            wrapMode: Text.Wrap
        }
        TextField {
            id: field

            visible: root.question.writes
            implicitWidth: body.width
            secret: root.question.secret
            label: root.question.label
            placeholder: label
            digits: root.question.digits
            readOnly: root.question.checking
            maximumLength: root.question.longest
            onEdited: error = ""
        }
        Loader {
            id: choice

            Layout.fillWidth: true
            visible: active
            active: root.question.choice !== null
            sourceComponent: root.question.choice
        }
    }
}
