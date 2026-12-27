import QtQuick
import Orla
import Orla.Services
import Orla.Shell

// Of a program in the background: the icon of its application, or the one that it shows by itself, or a symbol. Many of
// the second kind are only white or only black, so they get something behind them that makes them visible.
Item {
    id: root

    required property backgroundProgram entry
    readonly property appEntry application: Shell.application(entry.application)
    readonly property bool isKnown: application.id !== ""
    readonly property bool isPictured: !isKnown && entry.picture !== ""

    implicitWidth: Theme.roundSize
    implicitHeight: Theme.roundSize
    Accessible.ignored: true

    ApplicationIcon {
        visible: root.isKnown
        iconSize: root.width
        name: !root.isKnown || root.application.ownIcon ? "" : root.application.icon
        ownName: root.isKnown && root.application.ownIcon ? root.application.icon : ""
    }
    Rectangle {
        visible: root.isPictured
        anchors.fill: parent
        radius: width / 2
        color: root.entry.bright === Theme.dark ? Theme.fill2 : Theme.ink
    }
    Image {
        visible: root.isPictured
        anchors.centerIn: parent
        width: Theme.iconSize
        height: Theme.iconSize
        source: root.isPictured ? "image://program/" + root.entry.picture : ""
        sourceSize: Qt.size(Math.ceil(width * Screen.devicePixelRatio), Math.ceil(height * Screen.devicePixelRatio))
    }
    RoundSymbol {
        visible: !root.isKnown && !root.isPictured
        symbol: "windows"
    }
}
