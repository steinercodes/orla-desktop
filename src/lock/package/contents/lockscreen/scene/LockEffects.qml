pragma Singleton
import QtQuick
import Orla

// After a crash the locker draws without the graphics card, where blur and shadows do not exist.
QtObject {
    // Written by the scene, because only an item in a window knows how it is drawn.
    property bool accelerated: false

    readonly property bool available: accelerated && !Theme.highContrast && !Theme.powerSaving
}
