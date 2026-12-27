pragma ComponentBehavior: Bound
import QtQuick
import Orla
import Orla.Services

// What the program of a notice offers to do. The design has none, but real programs do.
Flow {
    id: root

    required property list<noticeAction> actions

    signal chosen(action: string)

    visible: actions.length > 0
    spacing: Theme.noticeButtonGap

    Repeater {
        model: root.actions

        Button {
            required property noticeAction modelData

            small: true
            // One that is too long ends with the notice.
            width: Math.min(implicitWidth, root.width)
            text: modelData.name
            onClicked: root.chosen(modelData.id)
        }
    }
}
