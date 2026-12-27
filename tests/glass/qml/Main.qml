pragma ComponentBehavior: Bound

import QtQml
import QtQuick
import Orla
import Orla.Glass

// Disposable proof scene (spec 0005): the real wallpaper, three islands, the dock and one panel.
QtObject {
    id: root

    required property url designDirectory

    property int glassAmount: 62
    property bool dark: false
    property bool highContrast: false
    property bool powerSaving: false

    // Measurement aids: another background, and shapes without their fill so that only the blur shows.
    property url background: designDirectory + (dark ? "img/orla-d.jpg" : "img/orla-l.jpg")
    property bool tiledBackground: false
    property bool fillVisible: true

    // panelExists destroys the whole window; panelShown only hides it.
    property bool panelExists: false
    property bool panelShown: true
    property int panelFrames: 0

    readonly property bool blurAvailable: BlurCapability.available
    readonly property bool glass: Theme.effectiveGlass > 0
    readonly property color frame: Theme.frame

    readonly property list<QtObject> content: [
        Binding {
            target: Theme
            property: "blurAvailable"
            value: BlurCapability.available
        },
        Binding {
            target: Theme
            property: "glassAmount"
            value: root.glassAmount
        },
        Binding {
            target: Theme
            property: "dark"
            value: root.dark
        },
        Binding {
            target: Theme
            property: "highContrast"
            value: root.highContrast
        },
        Binding {
            target: Theme
            property: "powerSaving"
            value: root.powerSaving
        },

        BackgroundSurface {
            source: root.background
            tiled: root.tiledBackground
        },
        BarSurface {
            fillVisible: root.fillVisible
        },
        DockSurface {
            fillVisible: root.fillVisible
        },
        Instantiator {
            model: root.panelExists ? 1 : 0
            delegate: PanelSurface {
                visible: root.panelShown
                fillVisible: root.fillVisible
                settings: root
                onFrameSwapped: root.panelFrames += 1
            }
        }
    ]
}
