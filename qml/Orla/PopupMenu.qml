import QtQuick
import QtQuick.Templates as T

// A menu inside of a window, under what opened it or where the pointer is. Its lines are those of MenuContent.
T.Popup {
    id: root

    property var items: []
    // What opened it, and if that was with the keyboard.
    property Item opener: null
    property bool byKeyboard: false

    // Where the pointer was, or beside of what has the keyboard: O.menu of design/orla-core.js. The coordinates are those
    // of the window.
    function openAt(x, y, lines, item, withKeyboard = false) {
        fill(lines, item)
        place(x, y)
        show(withKeyboard, false)
    }
    function fill(lines, item) {
        items = lines
        opener = item
        content.maximumHeight = T.Overlay.overlay.height - 2 * Theme.screenMargin
        content.layOut()
    }
    function place(x, y) {
        const margin = Theme.screenMargin
        parent = T.Overlay.overlay
        root.x = Math.round(Math.max(margin, Math.min(x, parent.width - content.implicitWidth - margin)))
        root.y = Math.round(Math.max(margin, Math.min(y, parent.height - content.implicitHeight - margin)))
    }
    function show(withKeyboard, toChecked) {
        // Before the menu takes the focus.
        byKeyboard = withKeyboard
        open()
        if (!byKeyboard) {
            content.clearMark()
        } else if (toChecked) {
            content.moveToChecked()
        } else {
            content.moveTo(false)
        }
    }
    // By the right end of the item, as the lists of design/Ajustes.dc.html.
    function openUnder(item, lines) {
        fill(lines, item)
        const from = item.mapToItem(null, 0, 0)
        const high = content.implicitHeight
        const under = from.y + item.height + Theme.selectMenuGap
        const above = from.y - Theme.selectMenuGap - high
        const fits = under + high <= T.Overlay.overlay.height - Theme.screenMargin || above < Theme.screenMargin
        place(from.x + item.width - content.implicitWidth, fits ? under : above)
        show(item.visualFocus, true)
    }

    width: content.implicitWidth
    height: content.implicitHeight
    padding: 0
    modal: true
    dim: false
    focus: true
    closePolicy: T.Popup.CloseOnEscape | T.Popup.CloseOnPressOutside
    transformOrigin: Item.TopRight
    onClosed: {
        opener?.forceActiveFocus(byKeyboard ? Qt.TabFocusReason : Qt.OtherFocusReason)
        // It may have the focus since the menu went away, for another reason.
        const control = opener as T.Control
        if (byKeyboard && control) {
            control.focusReason = Qt.TabFocusReason
        }
    }
    enter: Transition {
        PopAnimation { target: root.contentItem }
    }

    contentItem: MenuContent {
        id: content

        items: root.items
        overSheet: true
        transformOrigin: Item.TopRight
        onChosen: item => {
            root.close()
            item.run?.()
        }
    }
}
