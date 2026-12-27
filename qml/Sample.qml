import QtQuick
import Orla

// Token and icon smoke sample. Run with a compatible Qt 6 QML runtime.
Rectangle {
    width: 960
    height: 620
    color: Theme.solidFrame

    Column {
        x: 24
        y: 24
        spacing: 18
        width: parent.width - 48
        Text {
            text: "Orla"
            color: Theme.ink
            font { family: Theme.fontFamily; pixelSize: Theme.f5; weight: Font.Bold }
        }
        Row {
            spacing: 10
            Repeater {
                model: Object.keys(Theme.accents)
                Rectangle {
                    required property string modelData
                    width: 92
                    height: 36
                    radius: Theme.buttonRadius
                    color: Theme.accentColor(modelData)
                    Text {
                        anchors.centerIn: parent
                        text: Theme.accents[parent.modelData].name
                        color: Theme.dark ? Theme.accents[parent.modelData].onDark : "white"
                        font { family: Theme.fontFamily; pixelSize: Theme.f2; weight: Font.DemiBold }
                    }
                }
            }
        }
        Rectangle {
            width: parent.width
            height: iconGrid.height + 28
            radius: Theme.sheetRadius
            color: Theme.sheet
            border { width: 1; color: Theme.line }
            Flow {
                id: iconGrid
                x: 14
                y: 14
                width: parent.width - 28
                spacing: 6
                Repeater {
                    model: Object.keys(IconPaths.paths)
                    Column {
                        required property string modelData
                        width: 66
                        spacing: 3
                        Icon {
                            name: parent.modelData
                            iconSize: 20
                            iconColor: Theme.ink
                            anchors.horizontalCenter: parent.horizontalCenter
                        }
                        Text {
                            text: parent.modelData
                            width: 66
                            elide: Text.ElideRight
                            horizontalAlignment: Text.AlignHCenter
                            color: Theme.ink3
                            font { family: Theme.fontFamily; pixelSize: 9 }
                        }
                    }
                }
            }
        }
    }
}
