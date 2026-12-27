import QtQuick
import Orla
import Orla.Files

// The pointer and the keyboard over lists of files: they are selected, marked together, opened, dragged and have a menu,
// in the same way in a window (design/Arquivos.dc.html) and on the desktop (design/Main.dc.html). It goes over all of what
// can be marked, under the places where a name is written.
MouseArea {
    id: root

    // The lists, from the first one down. Each has "files", "places", "byKeyboard", "hoveredRow" and "renaming".
    required property var areas
    required property DragPicture ghost
    // What a person sees of it.
    property real seenTop: 0
    property real seenHeight: height
    // To answer another program: nothing is dragged, and one click never ends it.
    property bool choosing: false
    // Whether more than one can be selected.
    property bool several: true
    // Where the menu of the keyboard opens, when nothing is selected.
    property point corner: Qt.point(0, 0)

    readonly property var selection: [].concat(...areas.map(one => one.files.selectedEntries))
    readonly property var laidOut: areas.map(one => one.places.version)
    readonly property bool isRenaming: areas.some(one => one.renaming.toString() !== "")
    // Many are being marked, inside of this.
    property bool marks: false
    property rect marked
    property point here
    // Where the files that are being dragged were taken.
    property point grabbed

    signal opened(entries: var)
    // Where the pointer is, in the window. Without entries, it is for the folder itself.
    signal menuWanted(entries: var, x: real, y: real, byKeyboard: bool)
    // The keyboard went to this one, which may be out of sight.
    signal reached(area: Item, row: int)

    // Where a button went down: { x, y, hit, plain, touch }, or null.
    property var start: null
    // What was selected before, when it stays.
    property var before: []

    function clearSelection() {
        areas.forEach(one => one.files.clearSelection())
    }
    function stopRenaming() {
        areas.forEach(one => one.renaming = "")
    }
    function select(where, row, way) {
        if (way === FileList.Only || !several) {
            areas.filter(one => one !== where).forEach(one => one.files.clearSelection())
        }
        where.files.select(row, several ? way : FileList.Only)
    }
    // The one with the keyboard, or with the selection, or the first one that has something.
    function currentArea() {
        return areas.find(one => one.activeFocus) ?? areas.find(one => one.files.selected.length > 0) ?? areas.find(one => one.files.count > 0) ?? areas[areas.length - 1]
    }
    function focusFiles(byKeyboard) {
        const where = currentArea()
        where.byKeyboard = byKeyboard
        where.forceActiveFocus(byKeyboard ? Qt.TabFocusReason : Qt.OtherFocusReason)
    }
    // Its name becomes a field, in its place.
    function rename(url) {
        for (const where of areas) {
            const row = where.files.rowOf(url)
            if (row >= 0) {
                select(where, row, FileList.Only)
                reached(where, row)
                where.renaming = url
                return
            }
        }
    }
    // What is under a point: { area, row }, or null.
    function at(x, y) {
        for (const one of areas) {
            const inside = mapToItem(one, x, y)
            const row = one.places.rowsIn(Qt.rect(inside.x, inside.y, 1, 1))[0] ?? -1
            if (row >= 0) {
                return { area: one, row: row }
            }
        }
        return null
    }

    function move(event) {
        const where = currentArea()
        const count = where.files.count
        const current = where.files.current
        const next = where.places.step(current, event.key, seenHeight)
        if (next < 0) {
            return
        }
        const control = event.modifiers & Qt.ControlModifier
        const shift = event.modifiers & Qt.ShiftModifier
        let to = where
        let row = next
        // From one list to the other, where the first one ends.
        if (next === current && !shift && (event.key === Qt.Key_Down || event.key === Qt.Key_Up)) {
            const other = areas[areas.indexOf(where) + (event.key === Qt.Key_Down ? 1 : -1)]
            if (other !== undefined && other.files.count > 0) {
                to = other
                row = event.key === Qt.Key_Down ? 0 : other.files.count - 1
            }
        }
        to.byKeyboard = true
        if (control) {
            to.files.moveTo(row)
        } else {
            select(to, row, shift && count > 0 ? FileList.Extend : FileList.Only)
        }
        to.forceActiveFocus(Qt.TabFocusReason)
        reached(to, row)
    }
    // Whether the key was of the files.
    function press(event) {
        if (event.text === "" || event.key === Qt.Key_Escape) {
            writing.text = "" // The next letter begins another name.
        }
        const control = event.modifiers & Qt.ControlModifier
        const isPlain = !(event.modifiers & (Qt.ControlModifier | Qt.AltModifier | Qt.MetaModifier))
        const where = currentArea()
        switch (event.key) {
        case Qt.Key_Up:
        case Qt.Key_Down:
        case Qt.Key_Left:
        case Qt.Key_Right:
        case Qt.Key_Home:
        case Qt.Key_End:
        case Qt.Key_PageUp:
        case Qt.Key_PageDown:
            if (event.modifiers & (Qt.AltModifier | Qt.MetaModifier)) {
                return false
            }
            move(event)
            return true
        case Qt.Key_Space:
            // While a name is being written, a space is a part of it.
            if (writing.text !== "" && isPlain) {
                break
            }
            if (where.activeFocus && where.files.current >= 0) {
                where.byKeyboard = true
                select(where, where.files.current, control ? FileList.Toggle : FileList.Only)
                return true
            }
            return false
        case Qt.Key_Escape:
            if (selection.length === 0) {
                return false
            }
            clearSelection()
            return true
        case Qt.Key_Menu:
            openMenuHere()
            return true
        case Qt.Key_F10:
            if (event.modifiers & Qt.ShiftModifier) {
                openMenuHere()
                return true
            }
            return false
        }
        // The beginning of a name goes to it.
        if (isPlain && event.text !== "" && event.text >= " " && event.text !== "\u007f") {
            const isLonger = writing.text !== ""
            writing.text += event.text
            writing.restart()
            // The same letter again goes to the next one.
            const here = where.files.current
            const from = isLonger || !where.files.isSelected(here) ? here - 1 : here
            const row = where.files.find(writing.text, from)
            if (row >= 0) {
                where.byKeyboard = true
                select(where, row, FileList.Only)
                where.forceActiveFocus(Qt.TabFocusReason)
                reached(where, row)
            }
            return true
        }
        return false
    }
    function openMenuHere() {
        const where = currentArea()
        const row = where.files.current
        if (selection.length === 0 || row < 0) {
            const place = mapToItem(null, corner.x, seenTop + corner.y)
            menuWanted([], place.x, place.y, true)
            return
        }
        const place = where.places.place(row)
        const under = where.mapToItem(null, place.x + Theme.fileRowPadding, place.y + place.height)
        menuWanted(selection, under.x, under.y, true)
    }

    function follow() {
        const hit = containsMouse && !marks ? at(mouseX, mouseY) : null
        for (const one of areas) {
            one.hoveredRow = hit?.area === one ? hit.row : -1
        }
    }
    function mark() {
        const x = Math.max(0, Math.min(here.x, width))
        const y = Math.max(seenTop, Math.min(here.y, seenTop + seenHeight))
        marked = Qt.rect(Math.min(start.x, x), Math.min(start.y, y), Math.abs(x - start.x), Math.abs(y - start.y))
        areas.forEach((one, index) => {
            const from = mapToItem(one, marked.x, marked.y)
            one.files.selectRows(one.places.rowsIn(Qt.rect(from.x, from.y, Math.max(1, marked.width), Math.max(1, marked.height))), before[index])
        })
    }
    function stop() {
        start = null
        marks = false
        follow()
    }

    hoverEnabled: true
    acceptedButtons: Qt.LeftButton | Qt.RightButton
    onContainsMouseChanged: follow()
    // Something else may be under the pointer, although that did not move.
    onLaidOutChanged: Qt.callLater(follow)
    onPressed: mouse => {
        const hit = at(mouse.x, mouse.y)
        const control = mouse.modifiers & Qt.ControlModifier
        const shift = mouse.modifiers & Qt.ShiftModifier
        const touch = mouse.source !== Qt.MouseEventNotSynthesized
        const where = hit?.area ?? currentArea()
        const isSelected = hit !== null && hit.area.files.isSelected(hit.row)
        where.byKeyboard = false
        where.forceActiveFocus(Qt.MouseFocusReason)
        if (mouse.button === Qt.RightButton) {
            start = null
            if (!hit) {
                clearSelection()
            } else if (!isSelected) {
                select(hit.area, hit.row, FileList.Only)
            }
            const place = mapToItem(null, mouse.x, mouse.y)
            menuWanted(hit ? selection : [], place.x, place.y, false)
            return
        }
        start = { x: mouse.x, y: mouse.y, hit: hit, plain: !control && !shift, touch: touch }
        if (touch) {
            return // It may be the beginning of a movement.
        }
        if (!hit) {
            if (!control) {
                clearSelection()
            }
            before = areas.map(one => one.files.selected)
        } else if (shift) {
            select(hit.area, hit.row, FileList.Extend)
        } else if (control) {
            select(hit.area, hit.row, FileList.Toggle)
        } else if (!isSelected) {
            select(hit.area, hit.row, FileList.Only)
        }
    }
    onPositionChanged: mouse => {
        here = Qt.point(mouse.x, mouse.y)
        follow()
        if (!start || start.touch || !(mouse.buttons & Qt.LeftButton)) {
            return
        }
        const distance = Math.hypot(mouse.x - start.x, mouse.y - start.y)
        if (start.hit) {
            if (distance >= Theme.fileDragThreshold && !isRenaming && !choosing) {
                // One that Control has just taken out of the selection goes alone.
                const entry = start.hit.area.files.entry(start.hit.row)
                const isSelected = start.hit.area.files.isSelected(start.hit.row)
                grabbed = Qt.point(start.x, start.y)
                ghost.take(isSelected ? selection : [entry])
                stop()
            }
        } else if (several && (marks || distance >= Theme.marqueeThreshold)) {
            marks = true
            mark()
        }
    }
    onReleased: mouse => {
        const was = start
        const isClick = was !== null && !marks
        stop()
        if (!isClick || !was.hit || !was.plain || mouse.button !== Qt.LeftButton) {
            if (isClick && was.touch && !was.hit) {
                clearSelection()
            }
            return
        }
        select(was.hit.area, was.hit.row, FileList.Only)
        // A finger has no second click.
        const entry = was.hit.area.files.entry(was.hit.row)
        if ((was.touch || FilePreferences.oneClick) && (!choosing || entry.folder)) {
            opened([entry])
        }
    }
    onDoubleClicked: mouse => {
        const hit = at(mouse.x, mouse.y)
        start = null
        const entry = hit?.area.files.entry(hit.row)
        const isSecond = !FilePreferences.oneClick || (choosing && !entry?.folder)
        if (hit && isSecond && mouse.button === Qt.LeftButton && !(mouse.modifiers & (Qt.ControlModifier | Qt.ShiftModifier))) {
            opened([entry])
        }
    }
    onPressAndHold: mouse => {
        if (!start?.touch) {
            return
        }
        const hit = start.hit
        start = null
        if (hit) {
            select(hit.area, hit.row, FileList.Only)
        }
        const place = mapToItem(null, mouse.x, mouse.y)
        menuWanted(hit ? selection : [], place.x, place.y, false)
    }
    onCanceled: stop()

    Timer {
        id: writing

        property string text: ""

        interval: 1000
        onTriggered: text = ""
    }
}
