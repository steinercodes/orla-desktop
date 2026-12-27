import QtQuick
import Orla.Files

// Where files can be let go, from any program.
DropArea {
    // Those that are over it, until others come.
    property list<url> files: []

    keys: ["text/uri-list"]
    onEntered: drag => {
        const told = FileClipboard.filesIn(drag.getDataAsString("x-special/gnome-copied-files"))
        files = told.length > 0 ? told : drag.urls
    }
}
