import QtQuick
import Orla
import Orla.Recovery

// An ordinary window, so that the applications that are open can still be used and closed.
Window {
    id: root

    // As in src/session/exit_codes.h.
    readonly property int personLeft: 0
    readonly property int openAgain: 10
    // Any other number: the shell is tried again in a while.
    readonly property int noAnswer: 1

    readonly property int wantedHeight: Math.ceil(question.implicitHeight) + 2 * Theme.dialogPadding

    property list<string> missing: []

    // The compositor gives the window its first size, which would end a binding.
    function fit() {
        minimumHeight = 0
        maximumHeight = wantedHeight
        minimumHeight = wantedHeight
        height = wantedHeight
    }

    title: qsTr("Orla did not open")
    color: Theme.raised
    width: Theme.dialogWidth
    minimumWidth: Theme.dialogWidth
    maximumWidth: Theme.dialogWidth
    onWantedHeightChanged: fit()
    onClosing: Qt.exit(noAnswer)
    Component.onCompleted: {
        question.ensurePolished()
        fit()
        show()
        question.firstButton.forceActiveFocus(Qt.OtherFocusReason)
    }

    DialogBody {
        id: question

        x: Theme.dialogPadding
        y: Theme.dialogPadding
        width: parent.width - 2 * x
        title: qsTr("The bar and the dock did not open")
        text: (root.missing.length > 0
            ? qsTr("Orla was made for another version of a part of the system. Update Orla, and then try again.")
            : qsTr("Orla tried a few times. The journal of the session says why.")) + " "
            + qsTr("The applications that are open go on working. Ending the session closes them.")
        facts: root.missing.length > 0 ? [{ name: qsTr("Missing"), value: root.missing.join("\n") }] : []
        alternative: Terminal.available ? qsTr("Open the terminal") : ""
        refusal: qsTr("End the session")
        confirmation: qsTr("Try again")
        onDiverted: Terminal.open()
        onCanceled: Qt.exit(root.personLeft)
        onConfirmed: Qt.exit(root.openAgain)
    }
}
