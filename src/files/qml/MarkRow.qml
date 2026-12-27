import QtQuick
import QtQuick.Layouts
import Orla

// Something in a dialog that may be marked besides its answer.
RowLayout {
    id: root

    property string text: ""
    // What an assistive program says, when it is not the text.
    property string name: text
    property bool checked: false

    signal toggled(marked: bool)

    spacing: Theme.rowGap

    Label {
        Layout.fillWidth: true
        text: root.text
        wrapMode: Text.Wrap
        Accessible.ignored: true
    }
    Switch {
        id: mark

        text: root.name
        onToggled: root.toggled(checked)

        // The switch changes it by itself.
        Binding on checked { value: root.checked }
    }
}
