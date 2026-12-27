pragma Singleton
import QtQuick

// The five wallpapers of the design, O.WALLS of design/orla-core.js, in its order.
QtObject {
    readonly property var names: ({
        orla: qsTr("Orla"),
        dunas: qsTr("Dunes"),
        serra: qsTr("Hills"),
        corrente: qsTr("Current"),
        salinas: qsTr("Salt flats")
    })
    // Apart, because an object of QML has its names in alphabetical order.
    readonly property list<string> ids: ["orla", "dunas", "serra", "corrente", "salinas"]

    // Of one of them, or of a picture of the person. When that is gone, the first one takes its place.
    function picture(id, dark) {
        const own = ids.includes(id) ? "" : Desktop.ownWallpaper(id).toString()
        return own !== "" ? own : Qt.resolvedUrl("wallpapers/" + (ids.includes(id) ? id : ids[0]) + (dark ? "-d" : "-l") + ".jpg")
    }
    // That of a virtual desktop, which may have its own.
    function ofDesktop(id) {
        return Desktop.wallpaperPerDesktop && Desktop.desktopWallpapers[id] || Desktop.wallpaper
    }
    // The next one of the design.
    function after(id) {
        return ids[(ids.indexOf(id) + 1) % ids.length]
    }
}
