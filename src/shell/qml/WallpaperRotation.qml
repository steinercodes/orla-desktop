import QtQuick
import Orla.Settings

// Goes through the wallpapers, one after the other. The time counts from when the person asked for it.
Timer {
    required property int minutes
    // Shorter in the tests.
    property int minute: 60000

    interval: Math.max(1, minutes * minute)
    running: minutes > 0
    repeat: true
    onTriggered: Desktop.wallpaper = Wallpapers.after(Desktop.wallpaper)
}
