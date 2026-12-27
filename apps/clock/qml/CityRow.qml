import QtQuick
import Orla

// The time in another city. The button that removes it comes when the row is in use, and is always there in a wide
// window, as in the pictures of the design.
Item {
    id: root

    required property city entry
    property bool wide: false
    readonly property bool isInUse: hover.hovered || removing.activeFocus

    signal removed()

    function takeKeyboard() {
        removing.forceActiveFocus(Qt.TabFocusReason)
    }

    height: Math.max(Theme.clockCityHeight, names.implicitHeight)
    Accessible.role: Accessible.ListItem
    Accessible.name: qsTr("%1, %2, %3").arg(entry.name).arg(entry.time).arg(entry.difference)

    Rectangle {
        anchors.fill: parent
        radius: Theme.fileRowRadius
        color: hover.hovered ? Theme.fill : Qt.alpha(Theme.fill, 0)

        Behavior on color {
            enabled: Theme.motionEnabled
            ColorTransition {}
        }
    }
    HoverHandler { id: hover }
    TapHandler {
        acceptedDevices: PointerDevice.TouchScreen | PointerDevice.Stylus
        onTapped: root.takeKeyboard()
    }
    TextColumn {
        id: names

        x: Theme.clockCityPadding
        anchors.verticalCenter: parent.verticalCenter
        width: time.x - Theme.clockCityGap - x

        Label {
            width: parent.width
            text: root.entry.name
            weight: 600
            leading: Theme.clockCityLeading
            elide: Text.ElideRight
            Accessible.ignored: true
        }
        Label {
            width: parent.width
            text: root.entry.difference
            size: Theme.f1
            color: Theme.ink3
            elide: Text.ElideRight
            Accessible.ignored: true
        }
    }
    Label {
        id: time

        x: (root.wide || root.isInUse ? removing.x - Theme.clockCityGap : root.width - Theme.clockCityPadding) - width
        anchors.verticalCenter: parent.verticalCenter
        text: root.entry.time
        size: Theme.f4
        tabularDigits: true
        Accessible.ignored: true
    }
    IconButton {
        id: removing

        x: root.width - Theme.clockCityPadding - width
        anchors.verticalCenter: parent.verticalCenter
        width: Theme.clockCityButtonSize
        height: Theme.clockCityButtonSize
        // Nobody sees it, but at zero it would not be there for assistive programs.
        opacity: root.wide || root.isInUse ? 1 : .002
        symbol: "x"
        symbolSize: Theme.smallIconSize
        text: qsTr("Remove %1").arg(root.entry.name)
        focusPolicy: Qt.StrongFocus
        onClicked: root.removed()
        Keys.onDeletePressed: root.removed()
    }
}
