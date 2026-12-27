import QtQuick
import Orla.Files
import Orla.FilesApp

// The window where the person chooses what is brought into the gallery, over it.
ChooserWindow {
    id: root

    signal chosen(files: list<url>)

    modality: Qt.WindowModal
    choice: FileChoice {
        request: ({
            kind: "file", several: true, title: qsTr("Import pictures"), acceptText: qsTr("Import"),
            filters: [{ name: qsTr("Pictures"), types: Pictures.types }], folder: Places.folder("downloads")
        })
        onChosen: files => root.chosen(files)
    }
}
