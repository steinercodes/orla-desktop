import QtQuick
import Orla
import Orla.Files

// .foot of design/Arquivos.dc.html: how many things there are and what is selected. While something takes long, it says how
// much of it is done, which the prototype never needs.
Item {
    id: root

    property string status: ""
    property string selection: ""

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
            id: status

            visible: !work.visible
            width: Math.min(implicitWidth, parent.width)
            text: root.status
            elide: Text.ElideRight
        }
        Row {
            id: work

            visible: FileOperations.busy
            height: parent.height
            spacing: Theme.footGap
            onVisibleChanged: {
                if (visible) {
                    name.Accessible.announce(Errands.task, Accessible.Polite)
                }
            }

            Word {
                id: name

                text: Errands.task
            }
            Rectangle {
                id: bar

                anchors.verticalCenter: parent.verticalCenter
                visible: FileOperations.progress >= 0
                width: Theme.progressWidth
                height: Theme.usedBarHeight
                radius: Theme.usedBarRadius
                color: Theme.fill2
                Accessible.role: Accessible.ProgressBar
                Accessible.name: Errands.task
                Accessible.description: percent.text

                Rectangle {
                    width: Math.max(height, parent.width * Math.max(0, FileOperations.progress))
                    height: parent.height
                    radius: parent.radius
                    color: Theme.accent
                }
            }
            Word {
                id: percent

                visible: bar.visible
                text: Math.floor(100 * Math.max(0, FileOperations.progress)) + "%"
                Accessible.ignored: true
            }
            Spinner {
                anchors.verticalCenter: parent.verticalCenter
                visible: !bar.visible && work.visible
            }
            IconButton {
                anchors.verticalCenter: parent.verticalCenter
                implicitWidth: Theme.smallToolSize
                implicitHeight: Theme.smallToolSize
                focusPolicy: Qt.StrongFocus
                symbol: "x"
                symbolSize: Theme.smallIconSize
                text: qsTr("Cancel")
                onClicked: FileOperations.cancel()
            }
        }
        Word {
            visible: x > (work.visible ? work.width : status.width) + Theme.footGap
            x: parent.width - width
            text: root.selection
        }
    }
}
