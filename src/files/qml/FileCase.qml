import QtQml
import Orla.Files

// A question of an operation, FileOperations.question, as a dialog says it: a name that is taken, or something that did
// not work. Nothing is replaced unless the person says so, and that both stay is what comes marked.
QtObject {
    id: root

    property fileQuestion question: FileOperations.question
    // Of the "decisions".
    property int choice: 0
    property bool always: false
    // Somebody still has to answer it.
    property bool waits: false

    readonly property bool isConflict: question.kind === "conflict"
    readonly property bool joins: question.from.folder && question.to.folder
    readonly property var decisions: ["both", ...(question.canReplace ? ["replace"] : []), ...(question.canSkip ? ["skip"] : [])]
    readonly property string decision: decisions[choice] ?? "both"
    readonly property var options: decisions.map(one => one === "both" ? qsTr("Keep both") : one === "skip" ? qsTr("Skip") : joins ? qsTr("Join") : qsTr("Replace"))
    // Whether there may be more like this one, with the same answer.
    readonly property bool repeats: question.many && (isConflict || question.canSkip)

    readonly property string title: isConflict ? qsTr("“%1” already exists there").arg(question.to.name)
        : question.from.name !== "" ? qsTr("Something went wrong with “%1”").arg(question.from.name) : qsTr("Something went wrong")
    readonly property string text: !isConflict ? question.reason
        : decision === "both" ? qsTr("The new one will be called “%1”.").arg(question.freeName)
        : decision === "skip" ? qsTr("What is there stays as it is.")
        : joins ? qsTr("The two folders become one. For each file with the same name, you will be asked again.")
        : qsTr("What is there will be lost.")
    readonly property var facts: isConflict ? [
        { name: qsTr("New one"), value: describe(question.from) },
        { name: qsTr("Already there"), value: describe(question.to) }
    ] : []
    readonly property string confirmation: isConflict ? qsTr("Continue") : question.canSkip ? qsTr("Go on without it") : question.canRepeat ? qsTr("Try again") : ""
    readonly property string alternative: !isConflict && question.canSkip && question.canRepeat ? qsTr("Try again") : ""
    readonly property string refusal: isConflict ? qsTr("Cancel") : qsTr("Stop")

    // Before the answer, which may bring the next question.
    signal ended()

    function describe(entry) {
        return [entry.folder ? entry.typeName : FileTexts.size(entry.size), FileFacts.dateOf(entry.modified)].filter(Boolean).join(", ")
    }
    function begin(what) {
        question = what
        choice = 0
        always = false
        waits = true
    }
    function confirm() {
        end(isConflict ? decision : question.canSkip ? "skip" : "repeat")
    }
    function divert() {
        end("repeat")
    }
    // Also when its window goes away: what comes from there is still there.
    function stop() {
        end("stop")
    }
    function end(answer) {
        if (!waits) {
            return
        }
        const isForAll = always && repeats && answer !== "repeat" && answer !== "stop"
        waits = false
        ended()
        FileOperations.answer(answer, isForAll)
    }
}
