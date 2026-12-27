import QtQml
import Orla.Glass
import Orla.Monitors

QtObject {
    id: root

    required property string name
    required property bool primary
    required property url background
    required property bool tiledBackground

    readonly property list<QtObject> content: [
        BackgroundSurface {
            id: wallpaper

            source: root.background
            tiled: root.tiledBackground
        },
        BarSurface {
            id: bar

            fillVisible: true
        },
        DockSurface {
            id: dock

            fillVisible: true
            visible: root.primary
        },
        OutputPlacement {
            window: wallpaper
            output: root.name
        },
        OutputPlacement {
            window: bar
            output: root.name
        },
        OutputPlacement {
            window: dock
            output: root.name
        }
    ]

    // Objects are deleted later, but Qt moves the visible windows of a lost screen to another one right away.
    function close(): void {
        wallpaper.close();
        bar.close();
        dock.close();
    }
}
