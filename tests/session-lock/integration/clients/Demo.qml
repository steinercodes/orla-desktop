import QtQuick
import QtQuick.Templates as T
import Orla

// Stands for an open session with something private in it. The laboratory reads the commands from the output.
Window {
    id: root

    width: 1440
    height: 900
    visible: true
    visibility: Window.FullScreen
    color: Theme.sheet
    title: qsTr("Demonstração do bloqueio")

    FontLoader { source: "file:///orla/design/fontes/onest-latin.woff2" }

    component Choice: T.Button {
        id: choice

        required property string command

        anchors.horizontalCenter: parent.horizontalCenter
        implicitWidth: 460
        implicitHeight: 52
        Accessible.name: text
        Keys.onReturnPressed: click()
        onClicked: console.log("COMMAND", command)
        background: Rectangle {
            radius: 12
            color: choice.hovered ? Qt.darker(Theme.accent, 1.12) : Theme.accent
            border.width: choice.visualFocus ? 3 : 0
            border.color: Theme.ink
        }
        contentItem: Text {
            text: choice.text
            color: "#ffffff"
            font.family: Theme.fontFamily
            font.pixelSize: 16
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
        }
    }

    Column {
        anchors.centerIn: parent
        spacing: 18

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: qsTr("Sessão de demonstração")
            color: Theme.ink
            font.family: Theme.fontFamily
            font.pixelSize: 30
        }
        Text {
            width: 640
            text: qsTr("Este texto faz o papel de algo particular: não pode aparecer com a tela bloqueada.\n\n"
                + "Senha de teste: maresia42\nNunca digite aqui a sua senha verdadeira.")
            color: Theme.ink
            font.family: Theme.fontFamily
            font.pixelSize: 17
            wrapMode: Text.Wrap
            horizontalAlignment: Text.AlignHCenter
            bottomPadding: 12
        }
        Choice {
            focus: true
            text: qsTr("Bloquear")
            command: "lock"
        }
        Choice {
            text: qsTr("Bloquear e derrubar a tela após 5 segundos")
            command: "crash"
        }
        Choice {
            text: qsTr("Bloquear com uma pergunta extra (código 736251)")
            command: "question"
        }
    }
    Component.onCompleted: console.log("READY")
}
