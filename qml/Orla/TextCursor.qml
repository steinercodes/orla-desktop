import QtQuick

// Where the next letter goes, in a TextLine or in the text of a TextArea.
Rectangle {
    id: root

    required property var field
    property bool lit: true

    visible: field.cursorVisible && lit
    width: 1 / field.scale
    color: Theme.ink

    // Steady without motion. It starts over at every movement, so that it is always seen while typing.
    Timer {
        id: blink

        interval: Math.max(1, Application.styleHints.cursorFlashTime / 2)
        running: root.field.cursorVisible && Theme.motionEnabled && Application.styleHints.cursorFlashTime > 0
        repeat: true
        onRunningChanged: root.lit = true
        onTriggered: root.lit = !root.lit
    }
    Connections {
        target: root.field

        function onCursorPositionChanged() {
            root.lit = true
            if (blink.running) {
                blink.restart()
            }
        }
    }
}
