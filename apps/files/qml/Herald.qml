pragma Singleton
import QtQml
import Orla.App
import Orla.Files
import Orla.Services

// Tells the person, in the window that they use, what happened with their files. When there is no window, one opens for
// what cannot wait.
QtObject {
    id: root

    // For the next window, when something went wrong after the last one was closed.
    property string untold: ""

    signal said(text: string)

    function warn(text) {
        if (App.front !== null) {
            said(text)
        } else {
            untold = text
            App.openWindow()
        }
    }

    readonly property Connections errands: Connections {
        target: Errands
        function onSaid(text) { root.said(text) }
        function onWarned(text) { root.warn(text) }
    }
    readonly property Connections works: Connections {
        target: FileOperations
        function onQuestionChanged() {
            // Somebody has to answer it.
            if (FileOperations.question.kind !== "" && App.front === null) {
                App.openWindow()
            }
        }
    }
    readonly property Connections discs: Connections {
        target: Discs
        function onOpenedToRead(name) { root.warn(DiscNames.toRead(name)) }
        function onFailed(name, reason, programs) { root.warn(DiscNames.failure(name, reason, programs)) }
        function onEjected(drive, name) { root.warn(DiscNames.out(name)) }
    }
}
