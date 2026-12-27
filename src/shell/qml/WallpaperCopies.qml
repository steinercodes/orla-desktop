import QtQml
import Orla.Files
import Orla.Settings

// Pictures of the person that are not a wallpaper anymore do not stay in the computer: their copies are erased a while
// after the change, and when the session begins.
Timer {
    readonly property var used: [Desktop.wallpaper, ...Object.values(Desktop.desktopWallpapers)]

    interval: 90000
    running: true
    onUsedChanged: restart()
    onTriggered: OwnWallpapers.keepOnly(used)
}
