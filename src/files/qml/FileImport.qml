import QtQml
import Orla.Files

// Brings files into the folders of an application, with a copy of each. Nobody has to decide anything: nothing is
// written over something else, and what cannot be read stays where it is.
QtObject {
    id: root

    // What could not come, for when the others are here.
    property string reason: ""

    signal arrived(files: list<url>)
    // For the person.
    signal said(text: string)

    // At the end of a copy, with the reason why some of them are missing.
    function tell(text) {
        said([text, reason].filter(part => part !== "").join(". "))
        reason = ""
    }

    readonly property Connections operations: Connections {
        target: FileOperations
        function onQuestionChanged() {
            const question = FileOperations.question
            if (question.kind === "conflict") {
                FileOperations.answer("both", true)
            } else if (question.kind === "trouble") {
                root.reason = question.reason
                root.said(question.reason)
                FileOperations.answer(question.canSkip ? "skip" : "stop")
            }
        }
        function onMade(files) { root.arrived(files) }
    }
}
