import QtQuick
import Orla.Files
import Orla.FilesApp

// The window where the person chooses what is brought into the library, over it.
ChooserWindow {
    id: root

    signal chosen(files: list<url>)

    modality: Qt.WindowModal
    choice: FileChoice {
        request: ({
            kind: "file", several: true, title: qsTr("Import audio"), acceptText: qsTr("Import"),
            filters: [{ name: qsTr("Audio"), types: Library.audioTypes }], folder: Places.folder("downloads")
        })
        onChosen: files => root.chosen(files)
    }
}
