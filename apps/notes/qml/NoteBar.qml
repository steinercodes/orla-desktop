pragma ComponentBehavior: Bound
import QtQuick
import Orla

// .bar of design/Notas.dc.html: the name of the document, which can be changed there, and what can be done with it.
FocusScope {
    id: root

    required property string name
    required property string status
    required property bool narrow
    required property bool medium
    property bool finding: false

    signal renamed(name: string)
    signal findWanted()
    signal sizeWanted(by: int)
    signal menuWanted(button: Item)
    // To the text.
    signal finished()

    // What was already asked for, once.
    property string asked: ""

    // As it is now, whatever the person wrote.
    function reset() {
        asked = name
        writer.text = name
        writer.cursorPosition = 0
    }

    implicitHeight: Theme.toolBarHeight + 1
    onNameChanged: reset()

    component Letter: IconButton {
        id: letter

        required property int size

        focusPolicy: Qt.StrongFocus

        Label {
            anchors.centerIn: parent
            text: qsTr("A")
            size: letter.size
            weight: 600
            color: letter.lit ? Theme.ink : Theme.ink2
            Accessible.ignored: true
        }
    }

    Row {
        id: tools

        x: parent.width - Theme.toolBarPadding - width
        height: Theme.toolBarHeight
        spacing: Theme.toolBarGap

        Item {
            visible: !root.medium
            width: status.width + Theme.noteStatePadding
            height: parent.height

            Label {
                id: status

                anchors.verticalCenter: parent.verticalCenter
                text: root.status
                size: Theme.f1
                color: Theme.ink3
            }
        }
        IconButton {
            anchors.verticalCenter: parent.verticalCenter
            focusPolicy: Qt.StrongFocus
            symbol: "search"
            text: qsTr("Find in the text")
            checkable: true
            checked: root.finding
            // The strip under it says when it is there.
            onToggled: {
                checked = Qt.binding(() => root.finding)
                root.findWanted()
            }
        }
        Letter {
            anchors.verticalCenter: parent.verticalCenter
            visible: !root.narrow
            size: Theme.noteSmallLetter
            text: qsTr("Smaller letters")
            onClicked: root.sizeWanted(-1)
        }
        Letter {
            anchors.verticalCenter: parent.verticalCenter
            visible: !root.narrow
            size: Theme.noteLargeLetter
            text: qsTr("Larger letters")
            onClicked: root.sizeWanted(1)
        }
        IconButton {
            id: more

            anchors.verticalCenter: parent.verticalCenter
            focusPolicy: Qt.StrongFocus
            symbol: "more"
            text: qsTr("More options")
            onClicked: root.menuWanted(more)
        }
    }
    TextLine {
        id: writer

        x: Theme.toolBarPadding + Theme.noteNamePadding
        roomWidth: tools.x - Theme.toolBarGap - Theme.noteNamePadding - x
        roomHeight: Theme.toolBarHeight
        size: Theme.f3
        font.variableAxes: ({
                wght: 650
            })
        focus: true
        maximumLength: 255
        Accessible.name: qsTr("Name of the document")
        onEditingFinished: {
            if (!isInMenu && text !== root.name && text !== root.asked) {
                root.asked = text
                root.renamed(text)
            }
        }
        onAccepted: root.finished()
        Keys.onEscapePressed: {
            root.reset()
            root.finished()
        }
    }
    // The prototype has no sign of the keyboard here. It is the one of every control.
    Item {
        x: Theme.toolBarPadding
        y: (Theme.toolBarHeight - height) / 2
        width: writer.roomWidth + 2 * Theme.noteNamePadding
        height: Theme.iconButtonSize

        FocusRing {
            byKeyboard: writer.activeFocus && [Qt.TabFocusReason, Qt.BacktabFocusReason].includes(writer.focusReason)
            focused: writer.activeFocus
            controlRadius: Theme.iconButtonRadius
        }
    }
    Rectangle {
        y: Theme.toolBarHeight
        width: parent.width
        height: 1
        color: Theme.line
    }
}
