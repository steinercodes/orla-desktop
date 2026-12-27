import QtQuick
import Orla

// To find and to change words in the text: the strip under the bar of design/Notas.dc.html.
FocusScope {
    id: root

    required property int matches
    required property bool narrow
    required property bool editable
    property alias wanted: words.text
    property alias replacement: others.text

    signal nextWanted(backwards: bool)
    signal replaceWanted()
    signal finished()

    // With what is selected, when that is only a few words.
    function begin(selected) {
        if (selected !== "" && !selected.includes("\n") && !selected.includes("\u2029")) {
            words.text = selected
        }
        words.forceActiveFocus(Qt.ShortcutFocusReason)
        words.selectAll()
    }

    implicitHeight: Theme.controlHeight + 2 * Theme.noteStripPadding + 1
    Keys.onEscapePressed: finished()

    TextField {
        id: words

        x: Theme.toolBarPadding
        y: Theme.noteStripPadding
        width: Math.floor((buttons.x - Theme.toolBarGap - x - (others.visible ? Theme.toolBarGap : 0)) / (others.visible ? 2 : 1))
        focus: true
        placeholder: qsTr("Find")
        Keys.onReturnPressed: event => root.nextWanted(event.modifiers & Qt.ShiftModifier)
        Keys.onEnterPressed: event => root.nextWanted(event.modifiers & Qt.ShiftModifier)
    }
    TextField {
        id: others

        x: words.x + words.width + Theme.toolBarGap
        y: words.y
        width: words.width
        visible: root.editable
        placeholder: qsTr("Replace with")
        onAccepted: root.nextWanted(false)
    }
    Row {
        id: buttons

        x: parent.width - Theme.toolBarPadding - width
        y: words.y
        height: Theme.controlHeight
        spacing: Theme.toolBarGap

        Item {
            width: hits.width + 2 * Theme.noteHitsPadding
            height: parent.height

            Label {
                id: hits

                x: Theme.noteHitsPadding
                anchors.verticalCenter: parent.verticalCenter
                text: root.wanted === "" ? "" : qsTr("%n time(s)", "", root.matches)
                size: Theme.f1
                color: Theme.ink2
                tabularDigits: true
                onTextChanged: Accessible.announce(text, Accessible.Polite)
            }
        }
        Button {
            text: qsTr("Next")
            enabled: root.matches > 0
            onClicked: root.nextWanted(false)
        }
        Button {
            visible: !root.narrow && root.editable
            text: qsTr("Replace all")
            enabled: root.matches > 0
            onClicked: root.replaceWanted()
        }
    }
    Rectangle {
        y: parent.height - 1
        width: parent.width
        height: 1
        color: Theme.line
    }
}
