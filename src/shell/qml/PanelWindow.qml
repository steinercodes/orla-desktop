import QtQuick
import Orla

// A panel next to the button that opened it.
OverlayWindow {
    id: root

    // The most that fits there.
    readonly property real roomWidth: spot.maximumWidth
    readonly property real roomHeight: spot.maximumHeight

    // "place" is { anchor, passage, side, inset }: the button on its monitor, where that surface still gets the pointer,
    // and what PanelPlace needs for a vertical dock.
    function openAt(surface, place, item) {
        close()
        spot.screen = Qt.size(surface.Screen.width, surface.Screen.height)
        spot.anchor = place.anchor
        spot.side = place.side ?? ""
        spot.inset = place.inset ?? 0
        appear(surface, place.passage)
        panel.forceActiveFocus(item?.visualFocus ? Qt.TabFocusReason : Qt.OtherFocusReason)
    }

    radius: Theme.panelRadius

    PanelPlace {
        id: spot

        width: root.panel.width
        height: root.panel.height
    }
    Binding { root.panel.x: spot.x }
    Binding { root.panel.y: spot.y }
}
