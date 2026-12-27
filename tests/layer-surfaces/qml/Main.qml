import QtQml
import org.kde.layershell as LayerShell

// A plain QtObject parent keeps the surfaces independent, without transient parents.
QtObject {
    id: root

    readonly property BackgroundSurface background: BackgroundSurface {}
    readonly property BarSurface bar: BarSurface {}
    readonly property DockSurface dock: DockSurface {
        onPanelRequested: root.panel.show()
    }
    readonly property EdgeReservation leftEdge: EdgeReservation {
        edge: LayerShell.Window.AnchorLeft
    }
    readonly property EdgeReservation rightEdge: EdgeReservation {
        edge: LayerShell.Window.AnchorRight
    }
    readonly property PanelSurface panel: PanelSurface {}
}
