import QtQuick
import Orla

// .lk :focus-visible in design/orla-kit.css.
Rectangle {
    property bool shown: false

    anchors.fill: parent
    anchors.margins: -5
    color: "transparent"
    border.width: 2
    border.color: Theme.lockInk
    visible: shown
}
