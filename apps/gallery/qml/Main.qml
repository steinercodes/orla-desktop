pragma ComponentBehavior: Bound
import QtQuick
import Orla
import Orla.App
import Orla.Files

// The window of the application: design/Galeria.dc.html.
AppWindow {
    id: root

    // A picture that another program asked for has its folder around it, and not an album.
    property bool fromOutside: false
    readonly property PictureList seen: fromOutside ? around : shown
    property bool viewing: false
    // From the edge of the frame, where the design counts from the edge of the window.
    readonly property real edge: Theme.sheetMargin - Theme.frameSide

    function open(row) {
        shown.select(row)
        fromOutside = false
        viewing = true
        rest.forceActiveFocus(Qt.OtherFocusReason)
    }
    // As it was asked for: with one picture its folder, with many only them.
    function openFiles(files) {
        const there = Pictures.found(files)
        if (there.length === 0) {
            message.say(qsTr("This picture is not there anymore"))
            return
        }
        around.showFiles(there)
        around.select(around.rowOf(there[0]))
        fromOutside = true
        viewing = true
        rest.forceActiveFocus(Qt.OtherFocusReason)
    }
    function close(byKeyboard) {
        const last = view.entry.url
        viewing = false
        if (fromOutside && shown.rowOf(last) >= 0) {
            shown.select(shown.rowOf(last))
        }
        fromOutside = false
        grid.takeKeyboard(byKeyboard ? Qt.TabFocusReason : Qt.OtherFocusReason)
    }
    // These get an address, and never the entry of what is seen: that one is always the current one, also when another
    // picture has just taken its place.
    function star(picture: url) {
        Pictures.setFavorite(picture, !Pictures.isFavorite(picture))
    }
    function useAsWallpaper(picture: url) {
        const own = Albums.wallpaperOf(picture)
        if (own !== "") {
            Errands.useWallpaper(own)
        } else {
            Errands.useAsWallpaper(picture)
        }
    }
    function trash(list: PictureList, picture: url) {
        if (Albums.wallpaperOf(picture) === "") {
            list.leave(picture)
            FileOperations.trash([picture])
        }
    }
    function bring(files) {
        const good = Pictures.among(files)
        const from = good.filter(file => !Pictures.isHere(file))
        const refused = files.length - good.length
        const reason = refused === 0 ? "" : refused === 1 ? qsTr("“%1” is not a picture that Orla can open").arg(Places.entryOf(files.find(file => !good.includes(file))).name)
            : qsTr("%n of them are not pictures that Orla can open", "", refused)
        const to = Pictures.folderForNew()
        if (from.length === 0) {
            message.say(reason !== "" ? reason : qsTr("Already in the gallery"))
        } else if (to.toString() === "") {
            message.say(qsTr("There is no folder for pictures"))
        } else {
            bringing.reason = reason
            FileOperations.copy(from, to)
        }
    }
    function menuFor(list: PictureList, picture: url, inView: bool): var {
        const own = Albums.wallpaperOf(picture)
        const favorite = Pictures.isFavorite(picture)
        return [
            ...(inView ? [
                { label: qsTr("Rotate"), symbol: "rotate", run: () => view.stage.rotate() },
                { label: view.playing ? qsTr("Stop the slideshow") : qsTr("Slideshow"), symbol: view.playing ? "pause" : "play", keys: qsTr("Space"), disabled: list.count < 2, run: () => view.play() }
            ] : [{ label: qsTr("Open"), symbol: "open", keys: qsTr("Enter"), run: () => root.open(list.rowOf(picture)) }]),
            { label: favorite ? qsTr("Take out of the favorites") : qsTr("Mark as favorite"), symbol: "star", run: () => root.star(picture) },
            { label: qsTr("Use as wallpaper"), symbol: "wall", run: () => root.useAsWallpaper(picture) },
            { label: qsTr("Show in its folder"), symbol: "folder", disabled: own !== "", run: () => FileManager.show([picture], root) },
            { separator: true },
            { label: qsTr("Move to the trash"), symbol: "trash", keys: qsTr("Del"), danger: true, disabled: own !== "", run: () => root.trash(list, picture) }
        ]
    }

    title: viewing ? Albums.nameOf(view.entry) : qsTr("Gallery")
    // Of dados/aplicativos.json.
    preferredSize: Qt.size(920, 610)
    minimumWidth: 400 - 2 * Theme.frameSide
    minimumHeight: 340 - Theme.frameTop - Theme.frameSide
    onRequested: files => {
        // Without a picture it only comes to the front.
        if (files.length > 0) {
            openFiles(files)
        }
    }
    Component.onCompleted: {
        if (!viewing) {
            grid.takeKeyboard(Qt.OtherFocusReason)
        }
    }

    Binding {
        target: Pictures
        property: "wallpapers"
        value: Albums.wallpapers
    }
    PictureList {
        id: shown

        library: Pictures
        album: "all"
    }
    PictureList {
        id: around

        library: Pictures
    }
    Connections {
        target: root.seen
        // The last one went away.
        function onCountChanged() {
            if (root.viewing && root.seen.count === 0 && !root.seen.loading) {
                root.close(true)
            }
        }
    }

    AlbumSide {
        id: side

        visible: !root.viewing
        width: implicitWidth
        height: parent.height
        folded: root.isNarrow
        album: shown.album
        onChosen: name => shown.album = name
    }
    PictureGrid {
        id: grid

        visible: !root.viewing
        x: side.width
        y: Theme.contentLine
        width: parent.width - x - root.edge
        height: parent.height - y - root.edge
        pictures: shown
        narrow: root.isNarrow
        onOpened: row => root.open(row)
        onTrashWanted: row => root.trash(shown, shown.entry(row).url)
        onBringWanted: chooser.createObject(root, { transientParent: root })
        onDropped: files => root.bring(files)
        onMenuWanted: (row, x, y, byKeyboard) => menu.openAt(x, y, root.menuFor(shown, shown.entry(row).url, false), root.activeFocusItem, byKeyboard)
    }
    FocusScope {
        id: keys

        visible: root.viewing
        x: root.edge
        y: Theme.contentLine
        width: parent.width - 2 * root.edge
        height: parent.height - y - root.edge
        Keys.onPressed: event => event.accepted = view.press(event)

        // Has the keyboard while no button has it.
        Item {
            id: rest

            focus: true
        }
        PictureView {
            id: view

            anchors.fill: parent
            pictures: root.seen
            narrow: root.isNarrow
            onBackWanted: byKeyboard => root.close(byKeyboard)
            onStarWanted: root.star(entry.url)
            onWallpaperWanted: root.useAsWallpaper(entry.url)
            onTrashWanted: root.trash(root.seen, entry.url)
            onMenuWanted: (x, y, byKeyboard) => menu.openAt(x, y, root.menuFor(root.seen, entry.url, true), root.activeFocusItem, byKeyboard)
        }
    }

    Component {
        id: chooser

        PictureChooser {
            onChosen: files => root.bring(files)
        }
    }
    FileImport {
        id: bringing

        onSaid: text => message.say(text)
        onArrived: files => {
            if (shown.rowOf(files[0]) < 0) {
                shown.await(files)
            }
            tell(qsTr("%n picture(s) imported", "", files.length))
        }
    }
    Connections {
        target: FileOperations
        function onTrashed() {
            root.seen.look()
            message.say(qsTr("Moved to the trash"))
        }
        function onFailed() { root.seen.look() }
    }
    Connections {
        target: shown
        function onArrived() { grid.show() }
    }
    Connections {
        target: Errands
        function onSaid(text) { message.say(text) }
        function onWarned(text) { message.say(text) }
    }
    Connections {
        target: Pictures
        function onMarkFailed() { message.say(qsTr("The change could not be saved")) }
    }
    AppMenu { id: menu }
    AppMessage { id: message }
}
