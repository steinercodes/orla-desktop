pragma Singleton
import QtQml
import Orla.Settings

// The four albums of design/Galeria.dc.html, and what the pictures of Orla are called.
QtObject {
    readonly property var names: ({
        all: qsTr("All"),
        favorites: qsTr("Favorites"),
        wallpapers: qsTr("Wallpapers"),
        own: qsTr("Imported")
    })
    readonly property var symbols: ({ all: "image", favorites: "star", wallpapers: "wall", own: "upload" })
    readonly property list<string> ids: ["all", "favorites", "wallpapers", "own"]
    // By day and at night, as the two themes have them.
    readonly property var wallpapers: [].concat(...Wallpapers.ids.map(id => [false, true].map(dark => ({
        url: Wallpapers.picture(id, dark), kind: "image",
        name: (dark ? qsTr("%1 at night") : qsTr("%1 by day")).arg(Wallpapers.names[id])
    }))))

    // The one of Orla that this picture is, or empty.
    function wallpaperOf(url) {
        const text = url.toString()
        return text.startsWith("file:") ? "" : Wallpapers.ids.find(id => text.endsWith("/" + id + "-l.jpg") || text.endsWith("/" + id + "-d.jpg")) ?? ""
    }
    // Without what tells its type, as the prototype shows it.
    function nameOf(entry) {
        return entry.url.toString().startsWith("file:") ? entry.name.replace(/(.)\.[^.]+$/, "$1") : entry.name
    }
}
