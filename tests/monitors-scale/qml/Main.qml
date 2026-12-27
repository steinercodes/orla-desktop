pragma ComponentBehavior: Bound

import QtQml
import Orla
import Orla.Glass
import Orla.Monitors

// Disposable proof scene (spec 0008): wallpaper and bar on every output, dock on the primary one.
QtObject {
    id: root

    required property url designDirectory
    required property OutputModel outputs

    // Measurement aids.
    property url background: designDirectory + "img/orla-l.jpg"
    property bool tiledBackground: false

    readonly property list<QtObject> content: [
        Binding {
            target: Theme
            property: "blurAvailable"
            value: BlurCapability.available
        },
        Instantiator {
            model: root.outputs
            delegate: OutputSurfaces {
                background: root.background
                tiledBackground: root.tiledBackground
            }
            onObjectRemoved: (index, object) => (object as OutputSurfaces).close()
        }
    ]
}
