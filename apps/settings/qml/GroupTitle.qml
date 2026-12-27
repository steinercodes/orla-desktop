import QtQuick
import Orla

// .cap of design/orla-kit.css, as design/Ajustes.dc.html has it between two groups.
Item {
    property alias text: words.text

    implicitHeight: words.height + Theme.groupTitlePadding

    Label {
        id: words

        x: Theme.groupTitleInset
        y: Theme.groupTitlePadding
        width: parent.width - 2 * x
        size: Theme.f0
        weight: 600
        color: Theme.ink3
        elide: Text.ElideRight
        Accessible.role: Accessible.Heading
    }
}
