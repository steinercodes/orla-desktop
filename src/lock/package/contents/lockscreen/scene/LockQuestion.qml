import QtQuick
import Orla

// The dialog of askPower() in design/Main.dc.html, over the lock screen.
FocusScope {
    id: root

    property alias title: body.title
    property alias text: body.text
    property alias confirmation: body.confirmation
    property alias refusal: body.refusal

    signal confirmed()
    signal dismissed()

    Accessible.role: Accessible.Dialog
    Accessible.name: title
    Keys.onEscapePressed: dismissed()
    Component.onCompleted: body.firstButton.forceActiveFocus(Qt.TabFocusReason)

    Rectangle {
        anchors.fill: parent
        color: Theme.dialogVeil
    }
    // Nothing behind it gets a click.
    MouseArea {
        anchors.fill: parent
        onClicked: root.dismissed()
        onWheel: {}
    }
    Item {
        id: card

        anchors.centerIn: parent
        width: Math.min(Theme.dialogWidth, parent.width - 2 * Theme.dialogMargin)
        height: body.implicitHeight + 2 * Theme.dialogPadding

        MouseArea { anchors.fill: parent }
        DialogCard { anchors.fill: parent }
        DialogBody {
            id: body

            x: Theme.dialogPadding
            y: Theme.dialogPadding
            width: parent.width - 2 * x
            asks: false
            onConfirmed: root.confirmed()
            onCanceled: root.dismissed()
        }
        PopAnimation {
            target: card
            running: true
        }
    }
}
