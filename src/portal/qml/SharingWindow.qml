pragma ComponentBehavior: Bound
import QtQuick
import Orla
import Orla.Portal
import Orla.Surfaces

// Over everything, also over a window on the whole screen, for as long as something is shared. It is in the corner
// that neither the notices nor the buttons of windows use, and never takes the keyboard.
Window {
    id: root

    required property ActiveShares shares
    // Where the person is when it begins.
    required property var place

    readonly property list<rect> areas: {
        const areas = []
        for (let i = 0; i < notices.count; ++i) {
            const notice = notices.itemAt(i)
            if (notice) {
                areas.push(Qt.rect(column.x + notice.x, column.y + notice.y, notice.width, notice.height))
            }
        }
        return areas
    }

    function refresh() {
        if (shares.count === 0) {
            hide()
        } else if (!visible) {
            layer.output = place()
            show()
        }
    }

    title: qsTr("Screen shared")
    color: "transparent"
    flags: Qt.FramelessWindowHint
    visible: false
    // Its monitor went away, and an application still sees something.
    onVisibleChanged: {
        if (!visible && shares.count > 0) {
            again.restart()
        }
    }

    Connections {
        target: root.shares
        function onChanged() { root.refresh() }
    }
    Timer {
        id: again

        interval: 250
        onTriggered: root.refresh()
    }
    LayerSurface {
        id: layer

        window: root
        output: ""
        role: "dock"
        layer: LayerSurface.Overlay
        edges: Qt.TopEdge | Qt.BottomEdge | Qt.LeftEdge
        thickness: Theme.noticeWidth + 2 * Theme.noticeMargin
        // Beside what the bar and the dock take.
        zone: 0
    }
    WindowShape {
        window: root
        input: root.areas
        glass: root.areas
        radius: Theme.noticeRadius
        blurred: Theme.effectiveGlass > 0
    }
    Column {
        id: column

        x: Theme.noticeMargin
        anchors.bottom: parent.bottom
        anchors.bottomMargin: Theme.noticeMargin
        spacing: Theme.noticeSpacing

        Repeater {
            id: notices

            model: root.shares.all

            SharingNotice {
                onStopped: root.shares.stop(entry.id)
            }
        }
    }
}
