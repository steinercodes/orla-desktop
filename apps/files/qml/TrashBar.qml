import QtQuick
import Orla

// What the trash is for, and what is done with all of it: from design/Arquivos.dc.html.
Item {
    id: root

    property bool someSelected: false

    signal restoreWanted()
    signal emptyWanted()

    implicitHeight: Math.max(words.height, restoring.height) + 2 * Theme.trashBarVerticalPadding + 1

    Label {
        id: words

        x: Theme.trashBarStart
        y: Theme.trashBarVerticalPadding + Math.round((Math.max(height, restoring.height) - height) / 2)
        width: restoring.x - Theme.trashBarGap - x
        text: qsTr("The items stay here until you empty the trash.")
        color: Theme.ink2
        wrapMode: Text.Wrap
    }
    Button {
        id: restoring

        x: emptying.x - Theme.trashBarGap - width
        anchors.verticalCenter: words.verticalCenter
        text: root.someSelected ? qsTr("Restore") : qsTr("Restore everything")
        onClicked: root.restoreWanted()
    }
    Button {
        id: emptying

        x: parent.width - Theme.trashBarEnd - width
        anchors.verticalCenter: words.verticalCenter
        danger: true
        text: qsTr("Empty")
        onClicked: root.emptyWanted()
    }
    Rectangle {
        y: parent.height - 1
        width: parent.width
        height: 1
        color: Theme.line
    }
}
