import QtQuick
import Orla

// The name of a page, and what it is for.
Column {
    id: root

    required property string title
    property string note: ""

    spacing: Theme.pageTitleSpacing
    // The place of the note begins after its own margin, also when it is empty.
    bottomPadding: Theme.pageHeadingGap + (note === "" ? Theme.pageTitleSpacing : 0)

    Label {
        width: parent.width
        text: root.title
        size: Theme.f5
        weight: 700
        letterSpacing: -.025
        leading: 1.2
        wrapMode: Text.Wrap
        Accessible.role: Accessible.Heading
    }
    Label {
        width: parent.width
        visible: text !== ""
        text: root.note
        color: Theme.ink2
        wrapMode: Text.Wrap
    }
}
