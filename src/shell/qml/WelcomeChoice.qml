import QtQuick
import Orla

// Something that is on or off, in a step of the welcome.
SettingsRow {
    id: root

    required property bool on

    signal turned(on: bool)

    Switch {
        text: root.title
        checked: root.on
        onToggled: {
            root.turned(checked)
            checked = Qt.binding(() => root.on)
        }
    }
}
