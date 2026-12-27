import QtQuick
import org.kde.kwin as Compositor
import "rules.mjs" as Rules

// What the script remembers of a window: the place that it has, where it was before, and what happens during a drag.
Item {
    id: root

    required property var window
    required property var desk

    readonly property string windowId: String(window.internalId)
    readonly property bool ofShell: window.resourceClass === "orla-shell"
    // The part of the work area of its monitor that it has, or null.
    property var place: null
    property string output: ""
    // Its rectangle without a place, where it goes back to. Always there while it has a place.
    property var free: null
    // It had a place when it was maximized. KWin would give it that rectangle back, and not the one without a place.
    property bool returnsToFree: false
    // While it is dragged by its title: { place, free, returnsToFree, output, area, maximized } from before.
    property var drag: null
    // Where it goes when it is dropped now.
    property var drop: null
    // While one of its edges is dragged: { windows, places, moved, area, work, smallest }.
    property var division: null
    property var lastStep: null
    // Whether Escape ended that. KWin tells every end in the same way, but only then it asks for the rectangle of before,
    // after the drag and just before it says that it ended.
    property bool cancelled: false
    // What this just asked for, and how often it may still ask again.
    property var asked: null
    property int attempts: 0

    function rectOf(rect) {
        return { x: rect.x, y: rect.y, width: rect.width, height: rect.height }
    }
    function areEqual(one, other) {
        return ["x", "y", "width", "height"].every(side => Math.abs(one[side] - other[side]) < 1)
    }
    function canTakePlace() {
        return window.normalWindow && window.moveable && window.resizeable && !window.fullScreen
    }
    function isMaximized() {
        return window.maximizeMode === 3
    }
    // Of the window with its frame.
    function smallest() {
        const frame = window.frameGeometry
        const client = window.clientGeometry
        return {
            width: window.minSize.width + frame.width - client.width,
            height: window.minSize.height + frame.height - client.height
        }
    }

    // While an application has not yet answered to an earlier change, even to becoming active, KWin puts the window back to
    // where it was before that change when the answer comes. So this looks after the window for a while.
    function put(rect) {
        asked = rect
        attempts = 3
        guard.restart()
        window.frameGeometry = rect
    }
    function putAgain() {
        const area = window.frameGeometry
        if (asked && attempts > 0 && !drag && (Math.abs(area.x - asked.x) >= 1 || Math.abs(area.y - asked.y) >= 1)) {
            --attempts
            window.frameGeometry = asked
        }
    }

    // "wanted" is a place or Rules.maximized. "rest" are the other places of the layout, to offer them next.
    function take(wanted, rest, screen) {
        if (!canTakePlace()) {
            return
        }
        const target = screen ?? window.output
        window.minimized = false
        if (wanted === Rules.maximized) {
            // KWin maximizes it where its middle is, which may still be on the other monitor.
            if (target !== window.output) {
                Compositor.Workspace.sendClientToScreen(window, target)
            }
            window.setMaximize(true, true)
        } else {
            settle(wanted, target)
        }
        // The offer goes on, for the other side. Without the keyboard it would close.
        if (desk.placed !== windowId) {
            Compositor.Workspace.activeWindow = window
        }
        desk.offer(root, wanted, rest)
    }
    function settle(wanted, screen) {
        if (isMaximized()) {
            returnsToFree = false
            window.setMaximize(false, false)
        } else if (!place) {
            free = rectOf(window.frameGeometry)
        }
        free = free ?? Rules.middle(desk.workArea(screen))
        place = wanted.slice()
        output = screen.name
        apply()
    }
    // Puts it on its place, also when the work area or the gap changed.
    function apply() {
        const screen = desk.screenNamed(output) ?? window.output
        const work = desk.workArea(screen)
        output = screen.name
        put(Rules.fit(Rules.zone(work, desk.gap, place), smallest(), work))
    }
    // Without a place any more.
    function leaveTo(rect) {
        if (isMaximized()) {
            returnsToFree = false
            window.setMaximize(false, false)
        }
        place = null
        put(rect)
    }
    function release() {
        if (isMaximized()) {
            window.setMaximize(false, false)
        } else if (place) {
            place = null
            put(Rules.keepInside(free, desk.workArea(window.output)))
        }
    }

    // The title is being dragged. A window that had a place gets its size back under the pointer.
    function startDrag() {
        const area = rectOf(window.frameGeometry)
        drag = { place: place, free: free, returnsToFree: returnsToFree, output: output, area: area, maximized: isMaximized() }
        if (place) {
            place = null
            shrinkUnderPointer()
        }
        desk.dragged = root
        followPointer()
    }
    function shrinkUnderPointer() {
        const area = window.frameGeometry
        const pointer = Compositor.Workspace.cursorPos
        const part = (pointer.x - area.x) / area.width
        window.frameGeometry = {
            x: Math.round(pointer.x - free.width * part),
            y: area.y,
            width: free.width,
            height: free.height
        }
    }
    function followPointer() {
        const pointer = Compositor.Workspace.cursorPos
        const screen = Compositor.Workspace.screenAt(pointer)
        const wanted = desk.snaps && canTakePlace() ? Rules.placeUnder(pointer, screen.geometry) : null
        if (JSON.stringify(wanted) !== JSON.stringify(drop?.place ?? null) || (drop && drop.screen !== screen)) {
            drop = wanted ? { place: wanted, screen: screen } : null
            desk.preview(drop)
        }
    }
    function endDrag() {
        const before = drag
        const target = drop
        drag = null
        drop = null
        if (cancelled) {
            place = before.place
            free = before.free
            returnsToFree = before.returnsToFree
            output = before.output
        } else if (target) {
            take(target.place, null, target.screen)
        }
    }

    // An edge is being dragged: the windows that share it follow.
    function startDivision() {
        const windows = desk.neighbors(root)
        const work = desk.workArea(window.output)
        division = {
            windows: windows,
            places: windows.map(other => other.place),
            moved: windows.indexOf(root),
            area: rectOf(window.frameGeometry),
            work: { width: work.width + desk.gap, height: work.height + desk.gap },
            smallest: windows.map(other => {
                const size = other.smallest()
                return [(size.width + desk.gap) / (work.width + desk.gap), (size.height + desk.gap) / (work.height + desk.gap)]
            })
        }
    }
    function dividedAt(area) {
        const before = division.area
        const inner = Rules.innerEdges(division.places[division.moved])
        const moves = {
            left: (area.x - before.x) / division.work.width,
            right: (area.x + area.width - before.x - before.width) / division.work.width,
            top: (area.y - before.y) / division.work.height,
            bottom: (area.y + area.height - before.y - before.height) / division.work.height
        }
        return inner.filter(edge => moves[edge] !== 0).reduce(
            (places, edge) => Rules.divide(places, division.moved, edge, moves[edge], division.smallest), division.places)
    }
    function divide(places, except) {
        division.windows.forEach((other, i) => {
            // One of them may have closed since.
            if (other && other !== except) {
                other.place = places[i]
                other.apply()
            }
        })
    }
    function endDivision() {
        divide(cancelled || !lastStep ? division.places : dividedAt(lastStep), null)
        division = null
    }

    Connections {
        target: root.window
        enabled: root.drag !== null || root.division !== null
        function onFrameGeometryAboutToChange() {
            if (!root.window.move && !root.window.resize) {
                root.cancelled = true
            }
        }
    }
    Connections {
        target: root.window
        function onFrameGeometryChanged() {
            if (root.asked) {
                Qt.callLater(root.putAgain)
            }
        }
        function onInteractiveMoveResizeStarted() {
            root.asked = null
            root.lastStep = null
            root.cancelled = false
            if (root.window.move) {
                root.startDrag()
            } else if (root.window.resize && root.place) {
                root.startDivision()
            }
        }
        function onInteractiveMoveResizeStepped(geometry) {
            root.lastStep = root.rectOf(geometry)
            if (root.division) {
                root.divide(root.dividedAt(root.lastStep), root)
            }
        }
        function onInteractiveMoveResizeFinished() {
            if (root.drag) {
                root.desk.dragged = null
                root.desk.preview(null)
            }
            // At once: what comes later is about something else.
            if (root.division) {
                root.endDivision()
            } else if (root.drag) {
                root.endDrag()
            }
        }
        // Also with the button of its frame.
        function onMaximizedAboutToChange(mode) {
            root.asked = null
            if (mode === 3) {
                root.returnsToFree = root.place !== null
                if (!root.place) {
                    root.free = root.rectOf(root.window.frameGeometry)
                }
                root.place = null
            } else if (mode === 0 && root.returnsToFree) {
                root.returnsToFree = false
                Qt.callLater(() => {
                    if (root.drag) {
                        root.shrinkUnderPointer()
                    } else {
                        root.put(Rules.keepInside(root.free, root.desk.workArea(root.window.output)))
                    }
                })
            }
        }
    }
    Timer {
        id: guard

        interval: 1000
        onTriggered: root.asked = null
    }
}
