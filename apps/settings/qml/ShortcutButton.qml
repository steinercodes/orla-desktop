import QtQuick
import Orla

// The keys of an action. A click, and it waits for the new ones, which then do not do anything else.
KeyButton {
    id: root

    required property string title
    required property string shortcut

    text: qsTr("Change the shortcut of %1").arg(title)
    keys: GlobalKeys.keys(shortcut, GlobalKeys.revision)
    recording: GlobalKeys.recording === shortcut && shortcut !== ""
    message: recording ? qsTr("Press the keys…") : keys.length === 0 ? qsTr("None") : ""
    onClicked: recording ? GlobalKeys.cancel() : GlobalKeys.record(shortcut, Window.window)
    onActiveFocusChanged: {
        if (!activeFocus && recording) {
            GlobalKeys.cancel()
        }
    }
    Component.onDestruction: {
        if (recording) {
            GlobalKeys.cancel()
        }
    }
}
