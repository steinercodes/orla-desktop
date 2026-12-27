pragma ComponentBehavior: Bound
import QtQuick
import Orla.Files

// The properties of what is on the desktop. It is no question, but it is shown and closed like one.
Question {
    id: root

    readonly property FactsCase subject: FactsCase {}
    readonly property Component sample: FactsPicture { entries: root.subject.entries }

    function show(files, items) {
        subject.begin(files)
        subject.items = items
        asks = true
        renewed()
    }

    title: subject.title
    facts: subject.facts
    refusal: qsTr("Close")
    picture: sample
    onRefused: {
        asks = false
        subject.end()
    }
}
