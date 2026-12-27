import QtQuick
import Orla
import Orla.Files

// A place that takes the files that are let go on it, such as one of the side: [data-drop] of the prototype.
FileDropArea {
    id: root

    required property url folder
    property real radius: Theme.dropRadius
    property bool takes: false

    function follow(drag) {
        const action = FileDrag.actionFor(files, drag.supportedActions, folder)
        takes = FileDrag.changes(files, action, folder)
        drag.accept(takes ? action : Qt.IgnoreAction)
        return action
    }

    anchors.fill: parent
    enabled: folder.toString() !== ""
    onEntered: drag => {
        follow(drag)
        // The next ones come here too, whatever it is now: the person may press Control.
        drag.accepted = true
    }
    onPositionChanged: drag => follow(drag)
    onExited: takes = false
    onDropped: drop => {
        const action = follow(drop)
        if (takes) {
            Errands.put(files, folder, action)
        }
        takes = false
    }

    Rectangle {
        anchors.fill: parent
        visible: root.takes
        radius: root.radius
        color: Theme.selection2
        border.width: Theme.dropLine
        border.color: Theme.accent
    }
}
