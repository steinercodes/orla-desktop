import QtQml
import QtQuick
import QtQuick.Templates as T

// Browsers keep :focus-visible when their window becomes active again, for instance after its menu closed. Qt forgets that
// the focus came from the keyboard. One of these in a window remembers it.
QtObject {
    id: root

    required property Window window
    readonly property T.Control control: window.activeFocusItem as T.Control
    // The control that had the focus from the keyboard. It may be gone when the window is active again, and then the focus
    // is on the one that took its place.
    property T.Control kept: null
    property bool keeps: false

    // The next time that it opens is as the first one.
    readonly property Connections closings: Connections {
        target: root.window
        function onVisibleChanged() {
            if (!root.window.visible) {
                root.kept = null
                root.keeps = false
            }
        }
    }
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
            keeps = true
        } else if (control.focusReason !== Qt.ActiveWindowFocusReason) {
            kept = null
            keeps = false
        } else if (control === kept || (keeps && !kept)) {
            control.focusReason = Qt.TabFocusReason
        }
    }

    onControlChanged: look()
}
