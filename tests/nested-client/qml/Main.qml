import QtQuick
import QtQuick.Layouts
import QtQuick.Templates as T

// Disposable proof window (spec 0002). Colors and sizes are not Orla design tokens.
Window {
    id: root

    required property string socketName
    property int activationCount: 0

    width: 640
    height: 400
    minimumWidth: 480
    minimumHeight: 320
    visible: true
    color: "#20242b"
    title: qsTr("Prova de cliente aninhado")

    component InfoText: Text {
        color: "#f2f4f8"
        font.pixelSize: 16
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 32
        spacing: 16

        InfoText {
            objectName: "sessionText"
            text: qsTr("Plataforma: %1 · Socket: %2").arg(Qt.platform.pluginName).arg(root.socketName)
            elide: Text.ElideRight
            Layout.fillWidth: true
        }

        InfoText {
            objectName: "sizeText"
            text: qsTr("Tamanho: %1 × %2").arg(root.width).arg(root.height)
        }

        T.TextField {
            id: input

            objectName: "input"
            focus: true
            color: "#f2f4f8"
            font.pixelSize: 16
            leftPadding: 12
            verticalAlignment: TextInput.AlignVCenter
            Layout.fillWidth: true
            Layout.preferredHeight: 44
            Accessible.name: qsTr("Campo de texto")

            background: Rectangle {
                color: "#2c323c"
                radius: 8
                border.width: input.activeFocus ? 2 : 1
                border.color: input.activeFocus ? "#7ab8ff" : "#5b6472"
            }
        }

        InfoText {
            objectName: "echoText"
            text: qsTr("Digitado: %1").arg(input.text)
            elide: Text.ElideRight
            Layout.fillWidth: true
        }

        T.Button {
            id: button

            objectName: "button"
            text: qsTr("Contar")
            implicitWidth: 160
            implicitHeight: 44
            Accessible.name: text

            onClicked: root.activationCount += 1
            Keys.onReturnPressed: click()
            Keys.onEnterPressed: click()

            background: Rectangle {
                color: button.down ? "#1f5f9e" : button.hovered ? "#3a86d1" : "#2f74ba"
                radius: 8
                border.width: button.activeFocus ? 2 : 0
                border.color: "#ffffff"
            }
            contentItem: Text {
                text: button.text
                color: "#ffffff"
                font.pixelSize: 16
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
            }
        }

        InfoText {
            objectName: "countText"
            text: qsTr("Acionamentos: %1").arg(root.activationCount)
        }

        Item {
            Layout.fillHeight: true
        }
    }
}
