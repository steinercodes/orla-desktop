import QtQuick
import Orla

// The window of every menu of the shell.
OverlayWindow {
    id: root

    // Which menu of its surface this is. Empty while it is closed.
    property string kind: ""
    property var items: []
    // The line whose own menu is open beside it, or -1.
    property int branchOf: -1

    // "place" is where the menu goes on the monitor: { x, y, up, leftwards, passage }. With the keyboard on "item" the
    // first line of the menu is marked.
    function openAt(surface, place, lines, name, item) {
        close()
        if (lines.length === 0) {
            return
        }
        items = lines
        const margin = Theme.screenMargin
        const screen = surface.Screen
        content.maximumHeight = screen.height - 2 * margin
        content.layOut()
        const high = content.implicitHeight
        const above = Math.max(margin, place.y - high)
        const x = place.leftwards ? place.x - content.implicitWidth : place.x
        content.x = Math.round(Math.max(margin, Math.min(x, screen.width - content.implicitWidth - margin)))
        content.y = Math.round(place.up ? above
            : place.y + high <= screen.height - margin ? Math.max(margin, place.y)
            : place.y - high > 40 ? place.y - high : Math.max(margin, screen.height - high - margin))
        kind = name
        appear(surface, place.passage)
        if (item?.visualFocus) {
            content.moveTo(false)
        } else {
            content.clearMark()
        }
    }

    function openBranch(index, byKeyboard) {
        turn.stop()
        if (branchOf !== index) {
            const margin = Theme.screenMargin
            branch.items = items[index].items
            branch.maximumHeight = content.maximumHeight
            branch.layOut()
            const beside = content.x + content.width + Theme.menuPadding
            const fits = beside + branch.implicitWidth <= width - margin
            branch.x = fits ? beside : Math.max(margin, content.x - Theme.menuPadding - branch.implicitWidth)
            // Its first line is beside the one that it came from.
            const top = content.y + content.placeOf(index).y - Theme.menuPadding
            branch.y = Math.round(Math.max(margin, Math.min(top, height - branch.implicitHeight - margin)))
            branch.followsPointer = true
            branchOf = index
            arrival.restart()
        }
        if (byKeyboard) {
            branch.moveTo(false)
        }
    }
    function closeBranch() {
        turn.stop()
        const from = branchOf
        const hadKeyboard = branch.activeFocus
        branchOf = -1
        if (hadKeyboard) {
            content.markAt(from)
        }
    }

    title: qsTr("Menu")
    panel: content
    radius: Theme.menuRadius
    glass: [content, ...(branchOf >= 0 ? [branch] : [])].map(menu => Qt.rect(menu.x, menu.y, menu.width, menu.height))
    onLeft: {
        turn.stop()
        kind = ""
        branchOf = -1
    }

    // The pointer rests on a line before the menu beside it comes or goes.
    Timer {
        id: turn

        property int line: -1

        interval: Theme.menuBranchDelay
        onTriggered: {
            if (root.items[line].items) {
                root.openBranch(line, false)
            } else {
                root.closeBranch()
            }
        }
    }
    PopAnimation {
        id: arrival

        target: branch
    }

    MenuContent {
        id: content

        width: implicitWidth
        height: implicitHeight
        focus: true
        items: root.items
        transformOrigin: Item.Top
        openBranch: root.branchOf
        onChosen: item => root.choose(() => item.run?.())
        onMarked: (index, byKeyboard) => {
            turn.stop()
            if (index === root.branchOf) {
                return
            }
            if (byKeyboard) {
                root.closeBranch()
            } else {
                turn.line = index
                turn.start()
            }
        }
        onBranchRequested: (index, byKeyboard) => root.openBranch(index, byKeyboard)
        Keys.onEscapePressed: root.close()
    }
    MenuContent {
        id: branch

        width: implicitWidth
        height: implicitHeight
        visible: root.branchOf >= 0
        items: []
        transformOrigin: Item.TopLeft
        Accessible.name: root.items[root.branchOf]?.label ?? ""
        onChosen: item => root.choose(() => item.run?.())
        // The pointer arrived, over whatever lines it crossed.
        onMarked: turn.stop()
        Keys.onLeftPressed: root.closeBranch()
        Keys.onEscapePressed: root.closeBranch()
    }
}
