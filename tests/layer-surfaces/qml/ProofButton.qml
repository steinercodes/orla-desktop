import QtQuick
import QtQuick.Templates as T

T.Button {
    id: root

    implicitWidth: label.implicitWidth + 24
    implicitHeight: 30
    Accessible.name: text

    background: Rectangle {
        radius: 10
        color: root.down ? "#1f5f9e" : root.hovered ? "#3a86d1" : "#2f74ba"
    }
    contentItem: Text {
        id: label

        text: root.text
        color: "#ffffff"
        font.pixelSize: 14
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
    }
}
