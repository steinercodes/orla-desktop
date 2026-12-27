import QtQuick

// .face in design/orla-kit.css: who somebody is, in a circle. A picture, a symbol or the first letter of the name.
Rectangle {
    id: root

    required property string name
    property string symbol: ""
    property url picture: ""
    property string accent: "mare" // Of Theme.accents.
    property real letterSize: Theme.f2
    readonly property bool pictured: photo.status === Image.Ready
    // Nothing of it is still on its way.
    readonly property bool complete: photo.status !== Image.Loading

    implicitWidth: Theme.faceSize
    implicitHeight: width
    radius: width / 2
    // Behind a photograph, it would be a line around it.
    color: pictured ? "transparent" : (Theme.accents[accent] ?? Theme.accents.mare).light

    Text {
        anchors.centerIn: parent
        visible: root.symbol === "" && !root.pictured
        // A whole letter, also when it needs two units.
        text: ([...root.name.trim()][0] ?? "").toUpperCase()
        color: Theme.faceInk
        font.family: Theme.fontFamily
        font.pixelSize: root.letterSize
        font.weight: 650
        textFormat: Text.PlainText
        lineHeight: 1
        Accessible.ignored: true
    }
    Icon {
        anchors.centerIn: parent
        visible: root.symbol !== "" && !root.pictured
        name: root.symbol
        iconColor: Theme.faceInk
        iconSize: root.letterSize * 1.4
        strokeWidth: 1.7
    }
    RoundedClip {
        anchors.fill: parent
        radius: root.radius
        visible: root.pictured

        Image {
            id: photo

            anchors.fill: parent
            source: root.picture
            sourceSize: Qt.size(Theme.largeFaceSize * 3, Theme.largeFaceSize * 3)
            fillMode: Image.PreserveAspectCrop
            asynchronous: true
        }
    }
}
