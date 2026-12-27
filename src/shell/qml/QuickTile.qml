import QtQuick
import Orla

// .tile.duo of design/orla-kit.css: something of the computer to turn on, and perhaps a button with its options.
Rectangle {
    id: root

    property alias text: button.text
    property alias note: button.note
    property alias symbol: button.symbol
    property alias on: button.on
    // Without a state it only opens something.
    property alias toggles: button.checkable
    property alias acts: button.acts
    property bool hasOptions: false
    readonly property Item control: button
    readonly property Item options: more

    signal clicked()
    signal optionsRequested()

    implicitHeight: button.implicitHeight
    radius: Theme.quickTileRadius
    color: over.hovered ? Theme.fill2 : Theme.fill

    Behavior on color {
        enabled: Theme.motionEnabled
        ColorTransition {}
    }
    HoverHandler { id: over }
    RoundRow {
        id: button

        width: parent.width - (root.hasOptions ? more.width + Theme.chevronMargin : 0)
        leftPadding: Theme.quickTilePadding
        rightPadding: Theme.quickTileEndPadding
        topPadding: Theme.quickTileVerticalPadding
        bottomPadding: Theme.quickTileVerticalPadding
        checkable: true
        checked: button.on
        focus: true
        onClicked: {
            if (acts) {
                root.clicked()
            }
        }
    }
    IconButton {
        id: more

        visible: root.hasOptions
        x: button.width
        anchors.verticalCenter: parent.verticalCenter
        implicitWidth: Theme.chevronSize
        implicitHeight: Theme.controlHeight
        symbol: "right"
        symbolSize: Theme.smallIconSize
        text: qsTr("Options of %1").arg(root.text)
        onClicked: root.optionsRequested()
    }
}
