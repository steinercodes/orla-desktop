pragma ComponentBehavior: Bound
import QtQuick
import Orla
import Orla.Files

// What is selected, or the folder itself: the aside of design/Arquivos.dc.html.
FocusScope {
    id: root

    // What it is about: at least one.
    required property var entries
    // { bytes, measuring }, or null.
    property var size: null
    property int items: -1
    property bool canOpen: false

    signal openWanted()

    implicitWidth: Theme.infoWidth

    Rectangle {
        width: 1
        height: parent.height
        color: Theme.line
    }
    Flickable {
        id: view

        x: 1
        width: parent.width - 1
        height: parent.height
        contentHeight: content.height + 2 * Theme.infoVerticalPadding
        boundsBehavior: Flickable.StopAtBounds
        acceptedButtons: Qt.NoButton
        clip: true

        TextColumn {
            id: content

            x: Theme.infoPadding
            y: Theme.infoVerticalPadding
            width: view.width - 2 * x
            spacing: Theme.infoGap

            Item {
                width: parent.width
                height: Theme.infoPictureHeight

                FilePicture {
                    anchors.centerIn: parent
                    width: implicitWidth
                    height: implicitHeight
                    entry: root.entries[0]
                    iconSize: Theme.infoIconSize
                    pictureWidth: parent.width
                    pictureHeight: parent.height
                    whole: true
                }
            }
            Label {
                width: parent.width
                text: root.entries.length > 1 ? qsTr("%n item(s) selected", "", root.entries.length) : root.entries[0].name
                weight: 650
                leading: Theme.infoNameLeading
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WrapAtWordBoundaryOrAnywhere
                Accessible.role: Accessible.Heading
            }
            TextColumn {
                width: parent.width
                spacing: Theme.infoFactGap

                Item {
                    width: parent.width
                    height: 1 + Theme.infoFactsTop - Theme.infoFactGap

                    Rectangle {
                        width: parent.width
                        height: 1
                        color: Theme.line
                    }
                }
                Repeater {
                    model: FileFacts.beside(root.entries, root.size, root.items)

                    InfoFact {
                        required property var modelData

                        width: parent?.width ?? 0
                        name: modelData.name
                        value: modelData.value
                    }
                }
            }
            Button {
                visible: root.canOpen
                width: parent.width
                text: qsTr("Open")
                onClicked: root.openWanted()
            }
        }
    }
    ScrollBar {
        x: parent.width - width
        height: parent.height
        orientation: Qt.Vertical
        size: view.visibleArea.heightRatio
        position: view.visibleArea.yPosition
        near: over.hovered
        onPositionChanged: {
            if (pressed) {
                view.contentY = position * view.contentHeight
            }
        }
    }
    HoverHandler { id: over }
}
