pragma ComponentBehavior: Bound
import QtQuick
import Orla.App
import Orla.Files

// Shows the properties of some files.
AppDialog {
    id: root

    readonly property alias entries: root.subject.entries
    property alias items: root.subject.items
    readonly property FactsCase subject: FactsCase {}

    function show(files) {
        subject.begin(files)
        open()
        firstButton.forceActiveFocus(Qt.TabFocusReason)
    }

    title: subject.title
    facts: subject.facts
    confirmation: ""
    refusal: qsTr("Close")
    picture: FactsPicture { entries: root.subject.entries }
    onClosed: subject.end()
}
