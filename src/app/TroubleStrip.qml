pragma ComponentBehavior: Bound
import QtQuick
import Orla

// Something about the document that the person has to know, and what can be done about it. The prototype has no troubles:
// it is as the strip of the trash in design/Arquivos.dc.html.
Item {
    id: root

    property string text: ""
    // Each one is { label, run }. The first one is the last in the strip, where the other strips have theirs.
    property var actions: []

    implicitHeight: Math.max(words.height, actions.length > 0 ? Theme.controlHeight : 0) + 2 * Theme.trashBarVerticalPadding + 1
    Accessible.role: Accessible.AlertMessage
    Accessible.name: text
    onTextChanged: {
        if (text !== "") {
            Accessible.announce(text, Accessible.Assertive)
        }
    }

    Label {
        id: words

        x: Theme.trashBarStart
        y: Math.round((parent.height - 1 - height) / 2)
        width: buttons.x - Theme.trashBarGap - x
        text: root.text
        color: Theme.ink2
        wrapMode: Text.Wrap
        Accessible.ignored: true
    }
    Row {
        id: buttons

        x: parent.width - Theme.trashBarEnd - width
        y: Math.round((parent.height - 1 - height) / 2)
        layoutDirection: Qt.RightToLeft
        spacing: Theme.toolBarGap

        Repeater {
            model: root.actions

            Button {
                required property var modelData

                text: modelData.label
                onClicked: modelData.run()
            }
        }
    }
    Rectangle {
        y: parent.height - 1
        width: parent.width
        height: 1
        color: Theme.line
    }
}
