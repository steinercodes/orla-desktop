pragma Singleton
import QtQml
import Orla.Files

// The windows that are open and the document of each one.
QtObject {
    property var windows: []
    property bool isNew: true

    // The first one takes what was left of another time.
    function add(window) {
        windows = [...windows, window]
        if (isNew) {
            isNew = false
            const names = NoteRescue.rescue()
            if (names.length > 0) {
                window.tellRescued(names)
            }
        }
    }
    function remove(window) {
        windows = windows.filter(one => one !== window)
    }
    function windowOf(file) {
        return windows.find(one => Places.same(one.file, file)) ?? null
    }
}
