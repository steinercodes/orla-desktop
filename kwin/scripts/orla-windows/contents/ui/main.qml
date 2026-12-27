import QtQml
import QtQuick
import org.kde.kwin as Compositor
import "rules.mjs" as Rules

// Places, layouts and arrangements of windows. KWin decides where windows are, so this runs inside of it, and the shell
// draws all that is seen. Without the shell, windows still go to their places, only without a preview.
Item {
    id: root

    // The preferences, as the shell tells them. Until then, those of the design.
    property int gap: 8
    property bool snaps: true
    property bool suggests: true
    property bool opensMaximized: false

    // The one that is being dragged by its title.
    property var dragged: null
    property bool complete: false

    readonly property var all: Array.from({ length: windows.count }, (_, i) => windows.objectAt(i)).filter(one => one !== null)

    function screenNamed(name) {
        return Compositor.Workspace.screens.find(screen => screen.name === name)
    }
    function workArea(screen) {
        const area = Compositor.Workspace.clientArea(Compositor.Workspace.MaximizeArea, screen, Compositor.Workspace.currentDesktop)
        return { x: area.x, y: area.y, width: area.width, height: area.height }
    }
    function find(id) {
        return all.find(one => one.windowId === id)
    }
    // Those of this desktop that a person works with.
    function here() {
        return all.filter(one => one.canTakePlace() && isHere(one.window))
    }
    function isHere(window) {
        return window.onAllDesktops || window.desktops.includes(Compositor.Workspace.currentDesktop)
    }
    // Those with a place on the same monitor, which includes the window itself.
    function neighbors(one) {
        return here().filter(other => other.place && other.output === one.output && !other.window.minimized)
    }
    function onScreen(screen, rect) {
        return { output: screen.name, area: [rect.x - screen.geometry.x, rect.y - screen.geometry.y, rect.width, rect.height] }
    }

    // Where the dragged window goes when it is dropped now: { place, screen }, or null.
    function preview(drop) {
        if (drop) {
            const area = workArea(drop.screen)
            link.tell({ preview: onScreen(drop.screen, drop.place === Rules.maximized ? area : Rules.zone(area, gap, drop.place)) })
            placePreview()
        } else {
            link.tell({ preview: null })
        }
    }
    // The shell can only put it under all windows, as in the prototype, where it is often hidden. Here it goes over all of
    // them but the dragged one. KWin forgets this when the preview closes.
    function placePreview() {
        const order = Compositor.Workspace.stackingOrder
        const shown = order.find(window => window.resourceClass === "orla-shell" && window.utility)
        if (!dragged || !shown) {
            return
        }
        const others = order.filter(window => window !== dragged.window && window.layer === dragged.window.layer && !window.minimized && isHere(window))
        if (others.length > 0) {
            Compositor.Workspace.constrain(others[others.length - 1], shown)
        }
        Compositor.Workspace.constrain(shown, dragged.window)
    }
    // The one that has just taken a place, until the person goes to a window. Until then the shell may be offering others
    // for the space beside it.
    property string placed: ""

    // After a window took a place: the ones that can fill the rest of the screen.
    function offer(one, place, rest) {
        placed = one.windowId
        const taken = here().filter(other => other.place && !other.window.minimized).map(other => other.place)
        const spaces = suggests && place !== Rules.maximized ? Rules.spaceLeft(place, rest, taken) : []
        const others = here().filter(other => other !== one && !other.place)
        const windows = [...others.filter(other => !other.isMaximized()), ...others.filter(other => other.isMaximized())]
        if (spaces.length === 0 || windows.length === 0) {
            link.tell({ offer: null })
            return
        }
        const screen = screenNamed(one.output)
        link.tell({
            offer: Object.assign(onScreen(screen, Rules.zone(workArea(screen), gap, spaces[0])), {
                place: spaces[0],
                rest: spaces.slice(1),
                windows: windows.map(other => other.windowId)
            })
        })
    }

    function arrange(kind, screen) {
        const windows = here().filter(one => !one.window.minimized && one.window.output === screen)
        const order = Compositor.Workspace.stackingOrder
        const height = one => order.indexOf(one.window)
        if (kind === "cascade") {
            const area = workArea(screen)
            const sorted = windows.sort((one, other) => height(one) - height(other))
            const sizes = sorted.map(one => one.place || one.isMaximized() ? one.free ?? one.window.frameGeometry : one.window.frameGeometry)
            Rules.cascade(area, sizes).forEach((rect, i) => sorted[i].leaveTo(rect))
        } else {
            const sorted = kind === "columns" && windows.length > 1 ? windows.sort((one, other) => height(other) - height(one)) : windows
            const places = kind === "columns" ? Rules.columns(windows.length) : Rules.grid(windows.length)
            places.forEach((place, i) => {
                if (place === Rules.maximized) {
                    sorted[i].window.setMaximize(true, true)
                } else {
                    sorted[i].settle(place, screen)
                }
            })
        }
        link.tell({ offer: null })
    }
    // The work area or the gap is another one.
    function refit(alsoFree) {
        all.forEach(one => {
            if (one.drag || one.division) {
                return
            }
            if (one.place) {
                one.apply()
            } else if (alsoFree && one.canTakePlace() && !one.isMaximized()) {
                const rect = Rules.keepInside(one.window.frameGeometry, workArea(one.window.output))
                if (!one.areEqual(rect, one.window.frameGeometry)) {
                    one.put(rect)
                }
            }
        })
    }

    // The window goes with the person to another virtual desktop.
    function carry(number) {
        const desktop = Compositor.Workspace.desktops[number]
        withActive(one => {
            if (desktop) {
                const window = one.window
                window.desktops = [desktop]
                Compositor.Workspace.currentDesktop = desktop
                Compositor.Workspace.activeWindow = window
            }
        })
    }
    function currentNumber() {
        return Compositor.Workspace.desktops.indexOf(Compositor.Workspace.currentDesktop)
    }
    function withActive(action) {
        const active = Compositor.Workspace.activeWindow
        const found = active ? find(String(active.internalId)) : null
        // The offer has the keyboard, but the keys are still for the window that the person has just placed.
        const one = found?.ofShell ? find(placed) : found
        if (one?.canTakePlace()) {
            action(one)
        }
    }

    function obey(order) {
        if (order.preferences) {
            gap = order.preferences.gap
            snaps = order.preferences.snaps
            suggests = order.preferences.suggests
            opensMaximized = order.preferences.opensMaximized
            // The surfaces of the shell change at their own time.
            later.alsoFree = later.alsoFree || order.preferences.refit
            later.restart()
        }
        if (order.take) {
            find(order.take.window)?.take(order.take.place, order.take.rest, screenNamed(order.take.output))
        }
        if (order.arrange) {
            arrange(order.arrange.kind, screenNamed(order.arrange.output) ?? Compositor.Workspace.activeScreen)
        }
        if (order.desktop) {
            const desktops = Compositor.Workspace.desktops
            const desktop = desktops.find(one => one.id === order.desktop.id)
            if (desktop && order.desktop.position < desktops.length) {
                Compositor.Workspace.moveDesktop(desktop, order.desktop.position)
            }
        }
    }

    Component.onCompleted: complete = true

    // The shell gives them their keys, which may be of KWin itself until then (src/shell/shortcuts.cpp).
    component Key: Compositor.ShortcutHandler {}

    Key {
        name: "OrlaLeft"
        text: "Place the window on the left"
        sequence: "Meta+Left"
        onActivated: root.withActive(one => one.take(Rules.left, null, null))
    }
    Key {
        name: "OrlaRight"
        text: "Place the window on the right"
        sequence: "Meta+Right"
        onActivated: root.withActive(one => one.take(Rules.right, null, null))
    }
    Key {
        name: "OrlaUp"
        text: "Maximize the window"
        sequence: "Meta+Up"
        onActivated: root.withActive(one => one.take(Rules.maximized, null, null))
    }
    Key {
        name: "OrlaDown"
        text: "Restore or minimize the window"
        sequence: "Meta+Down"
        onActivated: root.withActive(one => {
            if (one.place || one.isMaximized()) {
                one.release()
            } else {
                one.window.minimized = true
            }
            link.tell({ offer: null })
        })
    }
    Key {
        name: "OrlaGrid"
        text: "Arrange the windows in a grid"
        sequence: "Meta+G"
        onActivated: root.arrange("grid", Compositor.Workspace.activeScreen)
    }
    Key {
        name: "OrlaCarryNext"
        text: "Take the window to the next desktop"
        sequence: "Meta+Shift+PgDown"
        onActivated: root.carry(root.currentNumber() + 1)
    }
    Key {
        name: "OrlaCarryPrevious"
        text: "Take the window to the previous desktop"
        sequence: "Meta+Shift+PgUp"
        onActivated: root.carry(root.currentNumber() - 1)
    }
    Instantiator {
        model: 9

        Key {
            required property int index

            name: `OrlaCarry${index + 1}`
            text: `Take the window to desktop ${index + 1}`
            sequence: `Meta+Shift+${index + 1}`
            onActivated: root.carry(index)
        }
    }
    ShellLink {
        id: link

        shellIsOpen: root.all.some(one => one.ofShell)
        onOrdered: order => root.obey(order)
    }
    Instantiator {
        id: windows

        model: Compositor.WindowModel {}

        FollowedWindow {
            desk: root
            Component.onCompleted: {
                if (root.complete && root.opensMaximized && !ofShell && !window.transient && canTakePlace() && window.maximizable) {
                    window.setMaximize(true, true)
                }
            }
        }
        onObjectAdded: (_, one) => {
            if (one.ofShell) {
                later.restart()
                root.placePreview()
            }
        }
    }
    Connections {
        target: Compositor.Workspace
        function onScreensChanged() { later.restart() }
        function onWindowActivated(window) {
            // Not with find(): a surface that has just been shown is not there yet. Between two windows none is active.
            if (window && window.resourceClass !== "orla-shell") {
                root.placed = ""
            }
        }
    }
    Connections {
        target: Compositor.Workspace
        enabled: root.dragged !== null
        function onCursorPosChanged() { root.dragged.followPointer() }
    }
    Timer {
        id: later

        property bool alsoFree: false

        interval: 250
        onTriggered: {
            root.refit(alsoFree)
            alsoFree = false
        }
    }
}
