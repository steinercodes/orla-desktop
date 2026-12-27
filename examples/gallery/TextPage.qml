pragma ComponentBehavior: Bound
import QtQuick
import Orla

Page {
    id: root

    title: qsTr("Text")
    note: qsTr("Onest in its sizes and weights, and JetBrains Mono for codes")

    Repeater {
        model: [
            { size: Theme.f0, weight: 400 }, { size: Theme.f1, weight: 400 }, { size: Theme.f2, weight: 400 },
            { size: Theme.f2, weight: 550 }, { size: Theme.f3, weight: 650 }, { size: Theme.f4, weight: 700 },
            { size: Theme.f5, weight: 700 }, { size: Theme.f1, weight: 400, fixedWidth: true }
        ]

        Label {
            required property var modelData
            width: root.contentColumnWidth
            text: qsTr("The tide comes in at 13:45, and the wind turns to the south.")
            size: modelData.size
            weight: modelData.weight
            fixedWidth: modelData.fixedWidth ?? false
            wrapMode: Text.Wrap
        }
    }
}
