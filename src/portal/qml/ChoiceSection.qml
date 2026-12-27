pragma ComponentBehavior: Bound
import QtQuick
import Orla
import Orla.Portal

// One kind of choice under its name: .cap of design/orla-kit.css.
Column {
    id: root

    required property string title
    required property var choices
    required property string chosen
    // For those that are not an application.
    property string symbol: ""

    signal picked(id: string)
    signal reached(item: Item)

    spacing: Theme.sideSpacing

    Item {
        width: parent.width
        height: caption.y + caption.implicitHeight + Theme.sideCaptionBottom

        Label {
            id: caption

            x: Theme.sideCaptionPadding
            y: Theme.sideCaptionTop
            width: parent.width - 2 * x
            text: root.title
            elide: Text.ElideRight
            color: Theme.ink3
            size: Theme.f0
            weight: 600
            Accessible.role: Accessible.Heading
        }
    }
    Label {
        x: Theme.sideCaptionPadding
        width: parent.width - 2 * x
        visible: rows.count === 0
        text: qsTr("Nothing to show here")
        wrapMode: Text.Wrap
        color: Theme.ink3
    }
    Repeater {
        id: rows

        model: root.choices

        ChoiceRow {
            required property var model

            width: root.width
            entry: model.entry
            symbol: root.symbol
            checked: root.chosen === entry.id
            onClicked: root.picked(entry.id)
            onActiveFocusChanged: {
                if (activeFocus) {
                    root.reached(this)
                }
            }
            // What is gone cannot stay chosen.
            Component.onDestruction: {
                if (root && checked) {
                    root.picked("")
                }
            }
        }
    }
}
