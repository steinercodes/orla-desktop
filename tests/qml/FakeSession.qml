import QtQuick

// Test stand-in with the members of LockContent (src/lock/reader) that the lock screen uses.
QtObject {
    property var notices: []
    property int unread: notices.length
    property var next: ({})
    property var media: ({})
    property var indicators: []
    property var actions: []
    property bool hasWindows: false
    property var trouble: ({})
    property var asked: []

    function act(action) { asked = asked.concat([action]) }
}
