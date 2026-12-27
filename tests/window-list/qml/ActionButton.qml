import QtQuick
import QtQuick.Templates as T

T.Button {
    id: root

    implicitWidth: label.implicitWidth + 20
    implicitHeight: 32
    Accessible.name: text

    background: Rectangle {
        radius: 8
        color: root.down ? "#1f5f9e" : root.hovered ? "#3a86d1" : "#2f74ba"
        border.width: root.activeFocus ? 2 : 0
        border.color: "#ffffff"
    }
    contentItem: Text {
        id: label

        text: root.text
        color: "#ffffff"
        font.pixelSize: 13
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
    }
}
