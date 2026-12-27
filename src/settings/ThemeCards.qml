pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Shapes
import Orla
import Orla.Settings

// Light, dark, or by the hour.
CardGrid {
    id: root

    minimumWidth: Theme.themeCardMinimumWidth
    spacing: Theme.themeCardSpacing
    fits: true
    Accessible.name: qsTr("Theme")

    // The two themes in one surface, divided as linear-gradient(100deg, …) does.
    component Halves: RoundedClip {
        id: halves

        required property string part
        required property string theme
        required property real division
        readonly property string first: Theme.pictureThemes[theme === "dark" ? "dark" : "light"][part]
        readonly property string second: Theme.pictureThemes[theme === "light" ? "light" : "dark"][part]
        // The gradient line crosses the center in this angle, and its length covers the corners.
        readonly property real angle: 100 * Math.PI / 180
        readonly property real across: Math.abs(width * Math.sin(angle)) + Math.abs(height * Math.cos(angle))
        readonly property real distance: (division - .5) * across
        readonly property real middle: width / 2 + distance / Math.sin(angle)
        readonly property real slope: height / 2 / Math.tan(angle)

        Rectangle {
            anchors.fill: parent
            color: halves.first
        }
        Shape {
            anchors.fill: parent
            visible: halves.first !== halves.second
            preferredRendererType: Theme.shapeRenderer

            ShapePath {
                strokeWidth: -1
                fillColor: halves.second
                startX: halves.middle - halves.slope
                startY: 0

                PathLine { x: halves.width; y: 0 }
                PathLine { x: halves.width; y: halves.height }
                PathLine { x: halves.middle + halves.slope; y: halves.height }
            }
        }
    }

    Repeater {
        model: [["light", qsTr("Light")], ["dark", qsTr("Dark")], ["time", qsTr("By the hour")]]

        ChoiceCard {
            id: card

            required property var modelData
            readonly property string theme: modelData[0]

            text: modelData[1]
            note: theme === "time" ? qsTr("Dark from 18:00 to 6:00") : ""
            checked: Appearance.theme === theme
            onClicked: Appearance.theme = theme

            RoundedClip {
                width: parent.width
                height: Math.round(width * 10 / 16)
                radius: Theme.pictureRadius

                Image {
                    anchors.fill: parent
                    source: Wallpapers.picture(Desktop.wallpaper, card.theme === "dark")
                    sourceSize.width: 480
                    fillMode: Image.PreserveAspectCrop
                    asynchronous: true
                }
                Item {
                    id: small

                    x: parent.width * .14
                    y: parent.height * .24
                    width: parent.width * .72
                    height: parent.height * .88

                    LayeredShadow {
                        radius: 8
                        layers: Theme.pictureWindowShadow
                    }
                    Halves {
                        anchors.fill: parent
                        radius: 8
                        part: "frame"
                        theme: card.theme
                        division: .5
                    }
                    Halves {
                        x: parent.width * .32
                        y: 11
                        width: parent.width - x - 5
                        height: parent.height - y
                        radius: 5
                        part: "sheet"
                        theme: card.theme
                        division: .27
                    }
                }
            }
            Item { width: 1; height: Theme.centeredCardTextGap }
            Label {
                width: parent.width
                text: card.text
                weight: 600
                horizontalAlignment: Text.AlignHCenter
                elide: Text.ElideRight
                Accessible.ignored: true
            }
        }
    }
}
