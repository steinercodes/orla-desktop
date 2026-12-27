import QtQuick
import Orla.Files
import Orla.FilesApp

// The window where the person chooses a file for the settings, over them.
ChooserWindow {
    id: root

    required property fileRequest request
    // With the address of the file.
    required property var run

    modality: Qt.WindowModal
    choice: FileChoice {
        request: root.request
        onChosen: files => root.run(files[0])
    }
}
