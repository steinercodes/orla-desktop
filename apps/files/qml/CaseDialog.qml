import QtQuick
import Orla.App
import Orla.Files

// Two things with the same name, or something that did not work in the middle of an operation.
AppDialog {
    id: root

    readonly property FileCase inquiry: FileCase {
        onEnded: root.close()
    }

    function ask(question) {
        root.inquiry.begin(question)
        open()
        firstButton.forceActiveFocus(Qt.TabFocusReason)
    }

    title: root.inquiry.title
    text: root.inquiry.text
    facts: root.inquiry.facts
    confirmation: root.inquiry.confirmation
    alternative: root.inquiry.alternative
    refusal: root.inquiry.refusal
    onConfirmed: root.inquiry.confirm()
    onDiverted: root.inquiry.divert()
    onClosed: root.inquiry.stop()

    FileCaseChoice {
        width: root.availableWidth
        visible: root.inquiry.isConflict || root.inquiry.repeats
        subject: root.inquiry
    }
}
