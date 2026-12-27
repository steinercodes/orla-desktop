import QtQml
import Orla.Files

// The folders that a window went through: hist and hi of design/Arquivos.dc.html.
QtObject {
    id: root

    // Of each step: { url, top }, where "top" is how far it was scrolled. They change together with which of them is here.
    property var walk: ({ steps: [{ url: Places.home, top: 0 }], step: 0 })
    readonly property var steps: walk.steps
    readonly property int step: walk.step
    readonly property url folder: walk.steps[walk.step].url
    readonly property string place: Places.placeOf(folder)
    readonly property bool isHome: place === "home"
    readonly property bool isTrash: place === "trash"
    readonly property bool canBack: step > 0
    readonly property bool canForward: step < steps.length - 1
    // Where the disc of this folder begins, or empty. As in the prototype, there is nothing above the start.
    property url drive: ""
    readonly property url above: isTrash ? Places.home : Places.parentOf(folder)
    readonly property bool canUp: !isHome && !Places.same(folder, drive) && above.toString() !== ""

    // Before it changes, and after it, with what to show: the place where it was, and where the person comes from.
    signal leaving()
    signal arrived(top: real, from: url)

    function isHere(url) {
        return Places.same(url, folder)
    }
    // Nothing before it.
    function begin(url) {
        walk = { steps: [{ url: url, top: 0 }], step: 0 }
    }
    function go(url) {
        if (isHere(url)) {
            return
        }
        const from = folder
        leaving()
        walk = { steps: [...steps.slice(0, step + 1), { url: url, top: 0 }], step: step + 1 }
        arrived(0, from)
    }
    function move(by) {
        if (steps[step + by] === undefined) {
            return
        }
        const from = folder
        leaving()
        walk = { steps: steps, step: step + by }
        arrived(steps[step].top, from)
    }
    function up() {
        if (canUp) {
            go(above)
        }
    }
    function keep(top) {
        steps[step].top = top
    }
    // The folder is not there any more. It is not a place to come back to either.
    function drop() {
        const from = folder
        leaving()
        const left = steps.slice(0, step).filter(one => !Places.same(one.url, from))
        walk = { steps: [...left, { url: Places.home, top: 0 }], step: left.length }
        arrived(0, from)
    }
}
