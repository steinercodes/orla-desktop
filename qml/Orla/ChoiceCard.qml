import QtQuick
import QtQuick.Templates as T

// .pick in design/orla-kit.css: one choice of a few, with a picture. The text and the note are what assistive programs
// read, and whoever fills the card also draws them.
T.AbstractButton {
    id: root

    default property alias content: column.data
    property string note: ""

    implicitHeight: Theme.cardPadding + column.implicitHeight + Theme.cardBottomPadding
    hoverEnabled: true
    Accessible.role: Accessible.RadioButton
    Accessible.name: text
    Accessible.description: note
    Accessible.checkable: true
    // The button writes over it when an assistive program starts.
    Accessible.onCheckableChanged: Accessible.checkable = true
    Accessible.checked: checked
    Accessible.onPressAction: click()
    Keys.onReturnPressed: event => { if (!event.isAutoRepeat) click() }
    Keys.onEnterPressed: event => { if (!event.isAutoRepeat) click() }

    transform: Translate {
        y: root.hovered && Theme.motionEnabled ? -Theme.cardLift : 0

        Behavior on y {
            enabled: Theme.motionEnabled
            NumberAnimation { duration: Theme.popDuration }
        }
    }
    background: Rectangle {
        radius: Theme.cardRadius
        color: root.hovered ? Theme.fill : Qt.alpha(Theme.fill, 0)

        Behavior on color {
            enabled: Theme.motionEnabled
            ColorTransition {}
        }
        Rectangle {
            readonly property real line: root.checked ? Theme.chosenCardLine : 1

            anchors.fill: parent
            anchors.margins: -line
            radius: parent.radius + line
            color: "transparent"
            border.width: line
            border.color: root.checked ? Theme.accent : Theme.controlLine
        }
        FocusRing {
            byKeyboard: root.visualFocus
            focused: root.activeFocus
            controlRadius: Theme.cardRadius
        }
    }
    contentItem: Item {
        Column {
            id: column

            x: Theme.cardPadding
            y: Theme.cardPadding
            width: root.width - 2 * Theme.cardPadding
        }
    }
}
