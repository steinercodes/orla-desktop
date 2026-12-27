import QtQuick
import Orla

// The name of a part of the side: .cap of design/orla-kit.css, with the space that is after it.
Item {
    id: root

    property alias text: words.text
    property bool folded: false

    // Not hidden as a whole: a list shows and hides the names of its parts on its own.
    height: folded ? 0 : Theme.sideCaptionTop + words.height + Theme.sideCaptionBottom + Theme.sideSpacing

    Label {
        id: words

        visible: !root.folded
        x: Theme.sideCaptionPadding
        y: Theme.sideCaptionTop
        width: parent.width - 2 * x
        size: Theme.f0
        weight: 600
        color: Theme.frameInk3
        elide: Text.ElideRight
        Accessible.role: Accessible.Heading
    }
}
