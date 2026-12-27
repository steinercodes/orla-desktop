import QtQuick
import Orla

// .foot of design/Notas.dc.html.
Item {
    id: root

    required property int words
    required property int characters
    required property string place
    required property int line
    required property int column
    required property bool narrow

    implicitHeight: Theme.footHeight
    clip: true

    component Word: Label {
        size: Theme.f0
        color: Theme.ink3
        tabularDigits: true
        anchors.verticalCenter: parent?.verticalCenter
    }

    Rectangle {
        width: parent.width
        height: 1
        color: Theme.line
    }
    Item {
        x: Theme.footPadding
        y: 1
        width: parent.width - 2 * x
        height: parent.height - 1

        Word {
            id: counts

            width: Math.min(implicitWidth, position.x - Theme.footGap)
            elide: Text.ElideRight
            text: qsTr("%1, %2").arg(qsTr("%Ln word(s)", "", root.words)).arg(qsTr("%Ln character(s)", "", root.characters))
        }
        Word {
            id: position

            x: parent.width - width
            text: qsTr("Line %1, column %2").arg(root.line).arg(root.column)
        }
        Word {
            visible: !root.narrow
            width: Math.min(implicitWidth, Math.max(0, position.x - counts.width - 2 * Theme.footGap))
            x: position.x - Theme.footGap - width
            text: root.place
            elide: Text.ElideMiddle
        }
    }
}
