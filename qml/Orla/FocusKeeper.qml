import QtQml
import QtQuick
import QtQuick.Templates as T

// Browsers keep :focus-visible when their window becomes active again, for instance after its menu closed. Qt forgets that
// the focus came from the keyboard. One of these in a window remembers it.
QtObject {
    id: root

    required property Window window
    readonly property T.Control control: window.activeFocusItem as T.Control
    // The control that had the focus from the keyboard.
    property T.Control kept: null

    readonly property Connections changes: Connections {
        target: root.control
        function onFocusReasonChanged() { root.look() }
    }

    function look() {
        // One that is losing it says so before the window does.
        if (!control?.activeFocus) {
            return
        }
        if (control.visualFocus) {
            kept = control
        } else if (control.focusReason !== Qt.ActiveWindowFocusReason) {
            kept = null
        } else if (control === kept) {
            control.focusReason = Qt.TabFocusReason
        }
    }

    onControlChanged: look()
}
