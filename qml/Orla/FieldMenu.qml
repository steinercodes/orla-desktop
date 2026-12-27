pragma ComponentBehavior: Bound
import QtQuick

// What a person can do with the text of a field, as the menu that browsers give to those of the design. The field is a
// TextLine or the text of a TextArea.
QtObject {
    id: root

    required property var field
    property PopupMenu menu: null
    readonly property bool isOpen: menu?.visible ?? false

    // Where the pointer is, in the field, or under the cursor.
    function openAt(x, y) {
        field.forceActiveFocus(Qt.MouseFocusReason)
        const place = field.positionAt(x, y)
        // What is selected stays so, unless the person points to another part.
        if (place < field.selectionStart || place > field.selectionEnd) {
            field.cursorPosition = place
        }
        show(x, y, false)
    }
    function openHere() {
        const cursor = field.cursorRectangle
        show(cursor.x, cursor.y + cursor.height, true)
    }
    function show(x, y, byKeyboard) {
        if (menu === null) {
            menu = popup.createObject(field)
        }
        const place = field.mapToItem(null, x, y)
        menu.openAt(place.x, place.y, lines(), field, byKeyboard)
    }
    function lines() {
        const has = field.selectedText !== ""
        // Nobody reads a password from here.
        const canRead = has && (field.echoMode ?? TextInput.Normal) === TextInput.Normal
        return [
            { label: qsTr("Undo"), symbol: "restart", keys: qsTr("Ctrl Z"), disabled: !field.canUndo, run: () => field.undo() },
            { separator: true },
            { label: qsTr("Cut"), symbol: "cut", keys: qsTr("Ctrl X"), disabled: !canRead || field.readOnly, run: () => field.cut() },
            { label: qsTr("Copy"), symbol: "copy", keys: qsTr("Ctrl C"), disabled: !canRead, run: () => field.copy() },
            { label: qsTr("Paste"), symbol: "paste", keys: qsTr("Ctrl V"), disabled: !field.canPaste || field.readOnly, run: () => field.paste() },
            { separator: true },
            { label: qsTr("Select everything"), symbol: "check", keys: qsTr("Ctrl A"), disabled: field.length === 0, run: () => field.selectAll() }
        ]
    }

    readonly property Component popup: Component { PopupMenu {} }
}
