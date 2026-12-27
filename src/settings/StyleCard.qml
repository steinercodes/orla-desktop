import QtQuick
import Orla
import Orla.Settings

// A style to choose, with its small picture: .pick of design/orla-kit.css, with the texts of design/Ajustes.dc.html.
ChoiceCard {
    id: root

    required property arrangement arrangement
    required property int windowRadius
    // At the end of the note, for something else.
    property real endRoom: 0

    RoundedClip {
        width: parent.width
        height: Math.round(width * 10 / 16)
        radius: Theme.pictureRadius

        StyleMiniature {
            anchors.fill: parent
            arrangement: root.arrangement
            windowRadius: root.windowRadius
        }
    }
    Item { width: 1; height: Theme.cardTextGap }
    Label {
        x: Theme.cardTextPadding
        width: parent.width - 2 * x
        // Not rounded up, or two rows of cards would be more than a pixel higher than in the design.
        height: Math.floor(lineBox)
        text: root.text
        weight: 650
        elide: Text.ElideRight
        Accessible.ignored: true
    }
    Item { width: 1; height: Theme.cardNoteGap }
    Label {
        x: Theme.cardTextPadding
        width: parent.width - 2 * x - root.endRoom
        text: root.note
        size: Theme.f1
        leading: 1.35
        color: Theme.ink2
        wrapMode: Text.Wrap
        Accessible.ignored: true
    }
}
