pragma ComponentBehavior: Bound
import QtQuick
import Orla.Files

// Two files with the same name, or something that did not work, in what was asked on the desktop or on the dock.
Question {
    id: root

    readonly property FileCase inquiry: FileCase {}
    readonly property Component choices: FileCaseChoice { subject: root.inquiry }
    readonly property Connections source: Connections {
        target: FileOperations
        function onQuestionChanged() {
            if (FileOperations.question.kind !== "") {
                root.inquiry.begin(FileOperations.question)
                root.renewed()
            }
        }
    }

    asks: inquiry.waits
    title: inquiry.title
    text: inquiry.text
    facts: inquiry.facts
    confirmation: inquiry.confirmation
    alternative: inquiry.alternative
    refusal: inquiry.refusal
    choice: inquiry.isConflict || inquiry.repeats ? choices : null
    onAccepted: inquiry.confirm()
    onDiverted: inquiry.divert()
    onRefused: inquiry.stop()
}
