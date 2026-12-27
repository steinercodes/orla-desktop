import QtQuick
import QtQuick.Window

// The icon of an application: its own, or the one that the design gives to its place. Always there: without one, a
// symbol takes its place. The program has to provide "image://application" (src/launcher/icon_provider.h).
Item {
    id: root

    // Its icon in the theme of the system, or one of Orla. Apart, so that no moment has the name of one as the other.
    property string name: ""
    property string ownName: ""
    // One of Orla for when the system does not have the other one, instead of the symbol.
    property string otherwise: ""
    property real iconSize: Theme.launcherIconSize
    // Of the symbol for an application without an icon.
    property color symbolFill: Theme.fill2
    property color symbolColor: Theme.ink2

    readonly property int pixels: Math.ceil(iconSize * Screen.devicePixelRatio)
    readonly property bool missing: ownName === "" && picture.status !== Image.Loading && picture.implicitWidth <= 1
    readonly property string shownName: ownName !== "" ? ownName : missing ? otherwise : ""

    // What is seen, for its shadow. Nothing for the symbol.
    readonly property Image shownPicture: own.visible ? own : picture.visible ? picture : null

    implicitWidth: iconSize
    implicitHeight: iconSize
    Accessible.ignored: true

    AppIcon {
        id: own

        anchors.fill: parent
        visible: root.shownName !== ""
        name: root.shownName
        iconSize: root.iconSize
    }
    Image {
        id: picture

        anchors.fill: parent
        visible: root.ownName === "" && !root.missing
        source: root.name === "" ? "" : "image://application/" + root.name
        sourceSize: Qt.size(root.pixels, root.pixels)
        fillMode: Image.PreserveAspectFit
        smooth: true
        mipmap: true
    }
    Rectangle {
        id: fallback

        anchors.fill: parent
        visible: root.missing && root.otherwise === ""
        radius: Theme.dockItemRadius * Math.min(1, root.iconSize / Theme.launcherIconSize)
        color: root.symbolFill

        Icon {
            anchors.centerIn: parent
            name: "windows"
            iconSize: root.iconSize / 2
            iconColor: root.symbolColor
        }
    }
}
