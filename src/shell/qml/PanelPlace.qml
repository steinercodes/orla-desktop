import QtQml
import Orla

// Where a panel goes next to the button that opened it: popPos() of design/Main.dc.html. The panel may change its size
// while it is open.
QtObject {
    id: root

    // Of the monitor, and of the button on it.
    property size screen: Qt.size(0, 0)
    property rect anchor: Qt.rect(0, 0, 0, 0)
    // For a vertical dock its side, and how far from that edge the panel stays.
    property string side: ""
    property real inset: 0
    // Of the panel.
    property real width: 0
    property real height: 0

    readonly property bool above: side !== "" || anchor.y > screen.height / 2
    readonly property real x: side === "left" ? inset : side === "right" ? screen.width - inset - width
        : Math.round(Math.max(Theme.screenMargin, Math.min(anchor.x + (anchor.width - width) / 2, screen.width - width - Theme.screenMargin)))
    // Beside a dock that is high on the monitor, the prototype lets it leave through the top.
    readonly property real y: side !== "" ? Math.max(Theme.screenMargin, Math.min(screen.height - Theme.screenMargin, Math.round(anchor.y + anchor.height)) - height)
        : above ? Math.round(anchor.y - Theme.panelGap) - height : Math.round(anchor.y + anchor.height + Theme.panelGap)
    // The most that fits there.
    readonly property real maximumWidth: screen.width - 2 * Theme.screenMargin
    readonly property real maximumHeight: side !== "" ? screen.height - 3 * Theme.screenMargin
        : Math.round(above ? anchor.y : screen.height - anchor.y - anchor.height) - 2 * Theme.panelGap
}
