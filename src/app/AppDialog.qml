import QtQuick
import QtQuick.Templates as T
import Orla

// A question inside of the window of an application: .veil and .dlg of design/orla-kit.css. What it asks for goes between
// its text and its buttons.
T.Dialog {
    id: root

    default property alias asked: body.asked
    property alias text: body.text
    property alias picture: body.picture
    property alias facts: body.facts
    property alias refusal: body.refusal
    property alias alternative: body.alternative
    property alias confirmation: body.confirmation
    property alias danger: body.danger
    // Whether it can be confirmed now.
    property alias ready: body.ready
    // Who gets the keyboard when there is nothing to write.
    readonly property Item firstButton: body.firstButton

    // It stays open until "close" is called, so that a wrong value can be told.
    signal confirmed()
    signal diverted()

    parent: T.Overlay.overlay
    x: Math.round((parent?.width - width) / 2)
    y: Math.round((parent?.height - height) / 2)
    width: Math.min(Theme.dialogWidth, (parent?.width ?? 0) - 2 * Theme.dialogMargin)
    implicitHeight: contentItem.implicitHeight + topPadding + bottomPadding
    height: Math.min(implicitHeight, (parent?.height ?? 0) - 2 * Theme.dialogMargin)
    padding: Theme.dialogPadding
    modal: true
    dim: true
    focus: true
    closePolicy: T.Popup.CloseOnEscape | T.Popup.CloseOnPressOutside

    T.Overlay.modal: Rectangle {
        color: Theme.dialogVeil
    }
    enter: Transition {
        PopAnimation { target: root.contentItem.parent }
    }
    background: DialogCard {}
    contentItem: DialogBody {
        id: body

        title: root.title
        confirmation: qsTr("Save")
        onConfirmed: root.confirmed()
        onDiverted: root.diverted()
        onCanceled: root.close()
    }

    function confirm() {
        body.confirm()
    }
}
