import QtQuick

// What a question lies on: .dlg of design/orla-kit.css.
Rectangle {
    radius: Theme.dialogRadius
    color: Theme.raised

    LayeredShadow {
        z: -1
        radius: Theme.dialogRadius
        layers: Theme.shadow3
    }
    Rectangle {
        anchors.fill: parent
        anchors.margins: -1
        radius: Theme.dialogRadius + 1
        color: "transparent"
        border.width: 1
        border.color: Theme.highContrast ? Theme.controlLine : Theme.rim
    }
}
