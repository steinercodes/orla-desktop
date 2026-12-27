import QtQuick

// Shows a window again that the compositor closed because its monitor went away. Its "visible" only says when it should be
// there, and nothing that it depends on changes in that moment.
Timer {
    id: root

    required property Window window
    required property bool wanted

    interval: 250
    repeat: true
    running: wanted && !window.visible
    onTriggered: window.show()
}
