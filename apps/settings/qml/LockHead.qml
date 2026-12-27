pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Shapes
import Orla
import Orla.Services
import Orla.Settings

// The four clocks of the lock screen, over its wallpaper.
CardGrid {
    id: root

    readonly property var names: ({ center: qsTr("In the center"), stacked: qsTr("Stacked"), corner: qsTr("In the corner"), hands: qsTr("Hands") })
    readonly property string wallpaper: LockPreferences.wallpaper || Wallpapers.ofDesktop(Desks.list.find(desktop => desktop.current)?.id ?? "")
    readonly property var parts: clock.time.split(":")
    property Clock clock: Clock { hours24: Desktop.hours24 }

    minimumWidth: Theme.lockCardMinimumWidth
    spacing: Theme.lockCardSpacing
    fits: true
    Accessible.name: qsTr("Clock")

    component Digits: Text {
        property real size: 27

        color: Theme.lockInk
        font.family: Theme.fontFamily
        font.pixelSize: size
        font.features: ({ tnum: 1, calt: 0 })
        textFormat: Text.PlainText
        Accessible.ignored: true
    }

    Repeater {
        model: ["center", "stacked", "corner", "hands"]

        ChoiceCard {
            id: card

            required property string modelData

            text: root.names[modelData]
            checked: LockPreferences.clock === modelData
            onClicked: LockPreferences.clock = modelData

            RoundedClip {
                id: picture

                width: parent.width
                height: Math.round(width * 10 / 16)
                radius: Theme.pictureRadius

                Image {
                    anchors.fill: parent
                    source: Wallpapers.picture(root.wallpaper, Theme.dark)
                    sourceSize.width: 480
                    fillMode: Image.PreserveAspectCrop
                    asynchronous: true
                }
                Rectangle {
                    anchors.fill: parent
                    color: Theme.lockPictureShade
                }
                Digits {
                    visible: card.modelData === "center"
                    anchors.horizontalCenter: parent.horizontalCenter
                    y: parent.height * .2
                    text: root.parts.join(":")
                    font.weight: 350
                }
                Digits {
                    visible: card.modelData === "stacked"
                    anchors.horizontalCenter: parent.horizontalCenter
                    y: parent.height * .16
                    size: 28
                    text: root.parts[0].padStart(2, "0")
                    font.weight: 700
                }
                Digits {
                    visible: card.modelData === "stacked"
                    anchors.horizontalCenter: parent.horizontalCenter
                    y: parent.height * .46
                    size: 28
                    text: root.parts[1]?.slice(0, 2) ?? ""
                    font.weight: 700
                }
                Digits {
                    visible: card.modelData === "corner"
                    x: parent.width * .09
                    y: parent.height * .86 - height
                    text: root.parts.join(":")
                    font.weight: 600
                }
                Shape {
                    visible: card.modelData === "hands"
                    x: (parent.width - 48) / 2
                    y: parent.height * .46 - 24
                    width: 48
                    height: 48
                    preferredRendererType: Theme.shapeRenderer

                    ShapePath {
                        scale: Qt.size(1.2, 1.2)
                        strokeColor: Theme.lockInk
                        strokeWidth: 1.8
                        fillColor: Theme.lockPictureDial
                        PathSvg { path: "M38 20A18 18 0 1 1 2 20A18 18 0 1 1 38 20z" }
                    }
                    ShapePath {
                        scale: Qt.size(1.2, 1.2)
                        strokeColor: Theme.lockInk
                        strokeWidth: 3
                        fillColor: "transparent"
                        capStyle: ShapePath.RoundCap
                        PathSvg { path: "M20 20V9M20 20l7 4" }
                    }
                }
            }
            Item { width: 1; height: Theme.centeredCardTextGap }
            Label {
                width: parent.width
                horizontalAlignment: Text.AlignHCenter
                text: card.text
                weight: 600
                elide: Text.ElideRight
                Accessible.ignored: true
            }
        }
    }
}
