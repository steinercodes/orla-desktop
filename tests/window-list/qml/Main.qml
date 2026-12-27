pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import Orla.WindowList

// Disposable proof window (spec 0004). Colors and sizes are not Orla design tokens.
Window {
    id: root

    required property WindowListModel windows

    width: 760
    height: 420
    visible: true
    color: "#20242b"
    title: qsTr("Prova de janelas reais")

    ListView {
        anchors.fill: parent
        anchors.margins: 20
        spacing: 8
        clip: true
        model: root.windows

        delegate: Rectangle {
            id: row

            required property string windowId
            required property string appId
            required property string appName
            required property string title
            required property bool active
            required property bool minimized

            width: ListView.view.width
            height: 56
            radius: 10
            color: row.active ? "#33506e" : "#2c323c"

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 14
                anchors.rightMargin: 14
                spacing: 8

                ColumnLayout {
                    spacing: 2
                    Layout.fillWidth: true

                    Text {
                        text: row.appName || qsTr("Aplicativo desconhecido (%1)").arg(row.appId)
                        color: "#f2f4f8"
                        font.pixelSize: 14
                        elide: Text.ElideRight
                        Layout.fillWidth: true
                    }
                    Text {
                        text: row.minimized ? qsTr("%1 · minimizada").arg(row.title) : row.title
                        color: "#b6bdc9"
                        font.pixelSize: 12
                        elide: Text.ElideRight
                        Layout.fillWidth: true
                    }
                }
                ActionButton {
                    text: qsTr("Focar")
                    onClicked: root.windows.activate(row.windowId)
                }
                ActionButton {
                    text: row.minimized ? qsTr("Restaurar") : qsTr("Minimizar")
                    onClicked: root.windows.setMinimized(row.windowId, !row.minimized)
                }
                ActionButton {
                    text: qsTr("Fechar")
                    onClicked: root.windows.close(row.windowId)
                }
            }
        }
    }
}
