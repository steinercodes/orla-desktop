import QtQuick
import Orla

// The name of a group, .cap with the padding of design/Ajustes.dc.html.
Item {
    property alias text: name.text

    implicitWidth: name.x + name.width
    implicitHeight: name.y + name.height

    Label {
        id: name

        x: 4
        y: 8
        size: Theme.f0
        weight: 600
        color: Theme.ink3
        Accessible.role: Accessible.Heading
    }
}
