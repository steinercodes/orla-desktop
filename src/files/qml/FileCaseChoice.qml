import QtQuick
import Orla
import Orla.Files

// What the person chooses in a FileCase.
Column {
    id: root

    required property FileCase subject

    spacing: Theme.dialogSpacing

    SegmentedControl {
        visible: root.subject.isConflict
        maximumWidth: root.width
        label: qsTr("What to do")
        options: root.subject.options
        onCurrentIndexChanged: root.subject.choice = currentIndex

        // The control changes it by itself, and a new question begins with the first one.
        Binding on currentIndex { value: root.subject.choice }
    }
    MarkRow {
        width: root.width
        visible: root.subject.repeats
        text: qsTr("The same for the next ones")
        checked: root.subject.always
        onToggled: marked => root.subject.always = marked
    }
}
