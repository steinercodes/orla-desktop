import QtQuick
import Orla.Shell

// The window that is being dragged in the overview. All monitors share it, because the pointer may go to another one.
QtObject {
    id: root

    property bool active: false
    property windowCell window
    // Of the pointer, in the coordinates of all monitors together.
    property point point
    // The desktop under the pointer, or "new", and the monitor that said it.
    property string target: ""
    property string output: ""

    // Each monitor tells what is under the pointer, or nothing.
    function report(name, desktop) {
        if (desktop !== "") {
            output = name
            target = desktop
        } else if (output === name) {
            output = ""
            target = ""
        }
    }
    function start(cell) {
        window = cell
        active = true
    }
    function stop() {
        active = false
        target = ""
        output = ""
    }
}
