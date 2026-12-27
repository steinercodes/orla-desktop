import QtQuick

// White text over a picture. The soft shade behind it is that of .dico .lb in design/orla-kit.css: without it, a light
// wallpaper would leave the text hard to read.
Label {
    id: root

    property var shade: Theme.textShade

    color: Theme.overviewInk

    Item {
        z: -1
        anchors.fill: parent
        anchors.leftMargin: -Theme.textShadeRoom
        anchors.rightMargin: -Theme.textShadeRoom
        anchors.topMargin: -Theme.textShadeRoom / 2
        anchors.bottomMargin: -Theme.textShadeRoom / 2

        OuterShadow {
            behind: 1
            layers: root.shade
            radius: Theme.textShadeRoom
        }
    }
}
