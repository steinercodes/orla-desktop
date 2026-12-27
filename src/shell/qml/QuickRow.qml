import QtQuick
import Orla

// .qrow of design/orla-kit.css: a device or a program in a page of the quick panel.
Rectangle {
    id: root

    property alias text: button.text
    property alias note: button.note
    property alias symbol: button.symbol
    property alias picture: button.picture
    property alias on: button.on
    property alias acts: button.acts
    property alias toggles: button.checkable
    // Only one of those around it can be on.
    property bool isExclusive: false
    // It asks for a password.
    property bool locked: false
    property bool busy: false
    // A click leads to a page.
    property bool leads: false
    // Beside what a click on the row does.
    property string action: ""
    readonly property Item control: button
    readonly property Item actionButton: acting
    property bool hasLevel: false
    property alias level: slider.level

    signal clicked()
    signal acted()
    signal levelChosen(percent: int)
    signal levelLeft()

    implicitHeight: Math.max(Theme.quickRowHeight, button.implicitHeight + 2 * Theme.quickRowVerticalPadding)
    radius: Theme.quickRowRadius
    color: over.hovered ? Theme.fill : Qt.alpha(Theme.fill, 0)

    Behavior on color {
        enabled: Theme.motionEnabled
        ColorTransition {}
    }
    HoverHandler { id: over }
    RoundRow {
        id: button

        // All of the row but what is beside it, so that it is easy to hit.
        width: parent.width - (ends.width > 0 ? ends.width + Theme.quickRowPadding + Theme.quickRowGap : 0)
        height: parent.height
        leftPadding: Theme.quickRowPadding
        rightPadding: ends.width > 0 ? 0 : Theme.quickRowPadding
        titleLeading: 1.3
        radius: Theme.quickRowRadius
        checked: button.on
        Accessible.role: !acts ? Accessible.StaticText : checkable ? Accessible.CheckBox
            : root.isExclusive ? Accessible.RadioButton : Accessible.Button
        Accessible.description: root.locked ? [note, qsTr("Protected by a password")].filter(Boolean).join(", ") : note
        onClicked: {
            // It keeps the focus while it is busy.
            if (acts && !root.busy) {
                root.clicked()
            }
        }
    }
    Row {
        id: ends

        x: parent.width - width - Theme.quickRowPadding
        height: parent.height
        spacing: Theme.quickRowGap

        Icon {
            visible: root.locked
            anchors.verticalCenter: parent.verticalCenter
            name: "lock"
            iconSize: Theme.smallIconSize
            iconColor: Theme.frameInk3
        }
        Spinner {
            visible: root.busy
            anchors.verticalCenter: parent.verticalCenter
        }
        Icon {
            visible: root.leads
            anchors.verticalCenter: parent.verticalCenter
            name: "right"
            iconSize: Theme.smallIconSize
            iconColor: Theme.ink
        }
        Button {
            id: acting

            visible: root.action !== ""
            anchors.verticalCenter: parent.verticalCenter
            small: true
            text: root.action
            Accessible.description: root.text
            onClicked: root.acted()
        }
        LevelSlider {
            id: slider

            visible: root.hasLevel
            anchors.verticalCenter: parent.verticalCenter
            width: Theme.quickRowSliderWidth
            label: root.text
            onChosen: percent => root.levelChosen(percent)
            onSettled: root.levelLeft()
        }
    }
}
