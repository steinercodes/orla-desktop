import QtQuick

// :focus-visible in design/orla-kit.css: a ring outside the control, or inside it when the control is in a clipped list.
// With the stronger focus, :root[data-ring=on] :focus, it also appears when the focus came from the pointer.
Rectangle {
    id: root

    // The control has the focus, given by the keyboard.
    property bool byKeyboard: false
    // The control has the focus, however it came.
    property bool focused: false
    property bool inset: false
    // The radius of the control the ring goes around.
    property real controlRadius: 0
    // Browsers draw square corners around a control without a radius.
    property bool square: false
    property color line: Theme.accent

    readonly property int margin: inset ? 0 : Theme.focusWidth + Theme.focusOffset

    anchors.fill: parent
    anchors.margins: -margin
    radius: square ? 0 : controlRadius + margin
    color: "transparent"
    border.width: Theme.focusWidth
    border.color: line
    visible: byKeyboard || (Theme.strongFocus && focused)
}
