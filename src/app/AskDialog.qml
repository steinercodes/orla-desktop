import QtQuick
import QtQuick.Layouts
import Orla

// Asks for a name, or to confirm something: O.ask of design/orla-core.js. The question is { title, text, label, value,
// confirmation, danger, length, secret, check, option, run }. With an "option" in the place of a "label", there is nothing
// to write: "run" gets whether the person marked it.
AppDialog {
    id: root

    property var question: ({})
    readonly property bool writes: question.label !== undefined

    function ask(what) {
        question = what
        field.text = what.value ?? ""
        field.error = ""
        field.revealed = false
        option.checked = false
        open()
        if (writes) {
            field.forceActiveFocus(Qt.TabFocusReason)
            field.selectAll()
        } else {
            firstButton.forceActiveFocus(Qt.TabFocusReason)
        }
    }

    title: question.title ?? ""
    text: question.text ?? ""
    confirmation: question.confirmation ?? ""
    danger: question.danger ?? false
    // Nothing that was written stays behind.
    onClosed: field.clear()
    onConfirmed: {
        const asked = question
        if (!writes) {
            const marked = option.checked
            close()
            asked.run(marked)
            return
        }
        // Any letter counts in a password.
        const written = asked.secret ? field.text : field.text.trim()
        const problem = written === "" ? qsTr("Write something") : asked.check?.(written) ?? ""
        if (problem !== "") {
            field.error = problem
            return
        }
        close()
        asked.run(written)
    }

    TextField {
        id: field

        visible: root.writes
        implicitWidth: root.availableWidth
        label: root.question.label ?? ""
        placeholder: label
        maximumLength: root.question.length ?? 24
        secret: root.question.secret ?? false
        onEdited: error = ""
    }
    RowLayout {
        visible: !root.writes && root.question.option !== undefined
        width: root.availableWidth
        spacing: Theme.rowGap

        Label {
            Layout.fillWidth: true
            text: root.question.option ?? ""
            wrapMode: Text.Wrap
            Accessible.ignored: true
        }
        Switch {
            id: option

            text: root.question.option ?? ""
        }
    }
}
