import QtQuick
import Orla

// Something about a file: its name, and under it what it is.
TextColumn {
    id: root

    required property string name
    required property string value

    Label {
        width: root.width
        text: root.name
        size: Theme.f0
        color: Theme.ink3
    }
    Label {
        width: root.width
        text: root.value
        wrapMode: Text.WrapAtWordBoundaryOrAnywhere
    }
}
