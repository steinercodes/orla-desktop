import QtQuick
import QtQuick.Dialogs

// A real program of Qt that asks for files, with the portals as its dialogs. The last argument is the folder.
Window {
    id: root

    width: 500
    height: 360
    visible: true
    title: "Asks"

    Timer {
        interval: 600
        running: true
        onTriggered: dialog.open()
    }
    FileDialog {
        id: dialog

        title: "Alguns arquivos"
        fileMode: FileDialog.OpenFiles
        nameFilters: ["Textos (*.txt)"]
        currentFolder: Qt.application.arguments[Qt.application.arguments.length - 1]
        onAccepted: {
            console.warn("chosen", selectedFiles.join(" "))
            root.close()
        }
        onRejected: {
            console.warn("nothing")
            root.close()
        }
    }
}
