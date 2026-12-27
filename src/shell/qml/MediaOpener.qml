import QtQml
import QtQuick
import Orla.Services
import Orla.Shell

// Brings the program that plays to the front. The shell does it with the window, because a program cannot do that on
// its own, and asks the program when it does not know which one it is.
QtObject {
    function open(from: Window) {
        const id = Media.application
        if (Shell.application(id).id !== "") {
            Shell.withToken(from, id, token => Shell.turnTo(id, token))
        } else {
            Media.raise()
        }
    }
}
