import QtQuick
import Orla
import Orla.Services
import Orla.Shell
import Orla.Surfaces

// The notices that just arrived, over everything. They never take the keyboard: whoever writes goes on.
Window {
    id: root

    required property string output
    required property screenLayout metrics
    readonly property alias layerSurface: surface
    readonly property bool wanted: surface.ready && !surface.rehearsing && Notices.cardCount > 0

    signal opened(notice: notice)
    signal chosen(notice: notice, action: string)

    title: qsTr("Notices")
    color: "transparent"
    flags: Qt.FramelessWindowHint
    visible: wanted
    onVisibleChanged: {
        if (!visible) {
            Notices.held = false
        }
    }

    LayerSurface {
        id: surface

        window: root
        output: root.output
        role: "dock"
        layer: LayerSurface.Overlay
        edges: Qt.TopEdge | Qt.BottomEdge | Qt.RightEdge
        thickness: content.implicitWidth + Theme.shadowRoom
    }
    WindowReturn { window: root; wanted: root.wanted }
    WindowShape {
        window: root
        input: content.areas
        glass: content.areas
        radius: Theme.noticeRadius
        blurred: Theme.effectiveGlass > 0
    }
    NoticeCards {
        id: content

        anchors.fill: parent
        metrics: root.metrics
        screenWidth: root.Screen.width
        onOpened: notice => root.opened(notice)
        onChosen: (notice, action) => root.chosen(notice, action)
    }
}
