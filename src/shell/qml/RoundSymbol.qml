import QtQuick
import Orla

// A symbol in a circle, which has the accent while what it stands for is on: .rd of design/orla-kit.css.
Rectangle {
    id: root

    property string symbol: ""
    property bool on: false

    width: Theme.roundSize
    height: width
    radius: width / 2
    color: on ? Theme.accent : Theme.fill2

    Behavior on color {
        enabled: Theme.motionEnabled
        ColorTransition { duration: Theme.liftDuration }
    }
    Icon {
        anchors.centerIn: parent
        name: root.symbol
        iconSize: Theme.iconSize
        iconColor: root.on ? Theme.accentInk : Theme.ink
    }
}
