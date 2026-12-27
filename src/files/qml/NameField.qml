import QtQuick
import Orla
import Orla.Files

// A new name for a file, in its place: the input of design/Arquivos.dc.html. What tells the type is not selected.
FocusScope {
    id: root

    property string name: ""
    property bool folder: false
    property bool centered: false
    property real size: centered ? Theme.f1 : Theme.f2
    property bool isOver: false

    signal accepted(name: string)
    signal givenUp()

    function end(accepts) {
        if (!isOver) {
            isOver = true
            if (accepts) {
                accepted(writer.text)
            } else {
                givenUp()
            }
        }
    }

    Component.onCompleted: {
        writer.text = name
        writer.forceActiveFocus(Qt.OtherFocusReason)
        writer.select(0, folder ? name.length : FileTexts.lengthOfBase(name))
    }

    Rectangle {
        anchors.fill: parent
        radius: Theme.buttonRadius
        color: Theme.raised

        InnerLine {
            border.width: Theme.fieldFocusWidth
            border.color: Theme.accent
        }
    }
    TextLine {
        id: writer

        x: Theme.fileNameFieldPadding
        roomWidth: root.width - 2 * x
        roomHeight: root.height
        size: root.size
        focus: true
        horizontalAlignment: root.centered ? TextInput.AlignHCenter : TextInput.AlignLeft
        Accessible.name: qsTr("New name")
        onAccepted: root.end(true)
        onActiveFocusChanged: {
            // Another window, or the menu of the field, is not the end of it.
            if (!activeFocus && Window.active && !isInMenu) {
                root.end(true)
            }
        }
        // The keys of the list do not count here.
        Keys.priority: Keys.AfterItem
        Keys.onPressed: event => {
            if (event.key === Qt.Key_Escape) {
                root.end(false)
            }
            event.accepted = true
        }
    }
    // The pointer writes here, and does not reach the list.
    MouseArea {
        anchors.fill: parent
        z: -1
        acceptedButtons: Qt.AllButtons
    }
}
