import QtQuick
import Orla

// Rows with a title: .cap and .qls of design/orla-kit.css.
Column {
    id: root

    default property alias rows: list.data
    property string title: ""

    width: parent.width
    Accessible.role: Accessible.Grouping
    Accessible.name: title

    Item {
        visible: root.title !== ""
        width: parent.width
        height: caption.implicitHeight + Theme.quickCaptionTop + Theme.quickCaptionBottom

        Label {
            id: caption

            x: Theme.quickCaptionPadding
            y: Theme.quickCaptionTop
            width: parent.width - 2 * x
            text: root.title
            size: Theme.f0
            weight: 600
            color: Theme.frameInk3
            elide: Text.ElideRight
            Accessible.ignored: true
        }
    }
    Rectangle {
        width: parent.width
        height: list.implicitHeight + 2 * Theme.quickListPadding
        radius: Theme.quickTileRadius
        color: Theme.fill

        Column {
            id: list

            x: Theme.quickListPadding
            y: Theme.quickListPadding
            width: parent.width - 2 * x
        }
    }
}
