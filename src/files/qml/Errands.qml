pragma Singleton
import QtQml
import Orla
import Orla.Files
import Orla.Services
import Orla.Settings

// What a person asks to be done with files, in any window or on the desktop, and what they are told about it.
QtObject {
    id: root

    // Of what is on its way, for its end: { folder, count }.
    property var moving: null
    // What takes long now.
    readonly property string task: {
        switch (FileOperations.task) {
        case "move":
            return qsTr("Moving…")
        case "trash":
            return qsTr("Moving to the trash…")
        case "restore":
            return qsTr("Restoring…")
        case "erase":
            return qsTr("Erasing…")
        default:
            return qsTr("Copying…")
        }
    }

    signal said(text: string)
    // Something went wrong: it is told also where nobody waits for it.
    signal warned(text: string)

    function put(files, folder, action) {
        if (Places.isInTrash(folder)) {
            FileOperations.trash(files)
        } else if (action === Qt.CopyAction) {
            FileOperations.copy(files, folder)
        } else {
            moving = { folder: folder, count: files.length }
            FileOperations.move(files, folder)
        }
    }
    function take(entries, cut) {
        const urls = movable(entries)
        if (urls.length === 0) {
            return
        }
        if (cut) {
            FileClipboard.cutOut(urls)
        } else {
            FileClipboard.copy(urls)
        }
        said((cut ? qsTr("Cut: %1") : qsTr("Copied: %1")).arg(FileTexts.items(urls.length)))
    }
    function paste(folder) {
        const files = FileClipboard.files
        if (files.length === 0) {
            return
        }
        if (FileClipboard.cut) {
            FileOperations.move(files, folder)
            // They are only there once.
            FileClipboard.clear()
        } else {
            FileOperations.copy(files, folder)
        }
    }
    function trash(entries) {
        const urls = movable(entries)
        if (urls.length > 0) {
            FileOperations.trash(urls)
        }
    }
    // The questions before something is gone, for AskDialog of src/app or for the shell. Nothing when there is none.
    function erasing(entries) {
        const gone = loose(entries)
        return gone.length === 0 ? null : {
            title: gone.length > 1 ? qsTr("Erase %n item(s) for good?", "", gone.length) : qsTr("Erase “%1” for good?").arg(gone[0].name),
            text: qsTr("There will be no way to get it back."), confirmation: qsTr("Erase"), danger: true,
            run: () => FileOperations.erase(gone.map(entry => entry.url))
        }
    }
    function emptying() {
        return TrashCan.count === 0 ? null : {
            title: qsTr("Empty the trash?"), text: qsTr("%n item(s) will be erased, and there will be no way to get them back.", "", TrashCan.count),
            confirmation: qsTr("Empty"), danger: true, run: () => FileOperations.emptyTrash()
        }
    }
    // One of the design, by its id. When each desktop has its own, only the shell knows which one is in front.
    function useWallpaper(id) {
        if (Desktop.wallpaperPerDesktop) {
            ShellRequests.useWallpaper(id)
        } else {
            Desktop.wallpaper = id
        }
        said(qsTr("Wallpaper changed"))
    }
    function useAsWallpaper(picture) {
        OwnWallpapers.make(picture, Theme.wallpaperBase)
    }
    function isIn(files, folder) {
        return files.length > 0 && Places.same(Places.parentOf(files[0]), folder)
    }
    // The folders that every person has stay where they are.
    function loose(entries) {
        return entries.filter(entry => !Places.isPlace(entry.url))
    }
    function movable(entries) {
        return loose(entries).map(entry => entry.url)
    }

    readonly property Connections works: Connections {
        target: FileOperations
        function onTrashed() { Sound.play("trash") }
        function onErased() { Sound.play("trash") }
        function onMade(files) {
            if (root.moving === null || !root.isIn(files, root.moving.folder)) {
                return
            }
            const name = Places.nameOf(root.moving.folder)
            root.said(files.length > 1 ? qsTr("%n item(s) moved to %1", "", files.length).arg(name) : qsTr("Moved to %1").arg(name))
            root.moving = null
        }
        function onRestoredElsewhere(folder) {
            root.warned(qsTr("The folder where it was is gone. It is in %1").arg(folder))
        }
        function onFailed(reason) {
            root.moving = null
            root.warned(reason)
        }
    }
    readonly property Connections wallpapers: Connections {
        target: OwnWallpapers
        function onMade(id) { root.useWallpaper(id) }
        function onFailed() { root.warned(qsTr("This picture cannot be opened")) }
    }
    readonly property Connections programs: Connections {
        target: FileOpener
        function onFailed(reason) { root.warned(reason) }
    }
}
