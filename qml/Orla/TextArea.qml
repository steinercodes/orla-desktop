pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T

// A text of many lines that a person writes, with nothing around it: the textarea of design/Notas.dc.html. Its text is
// drawn at twice the size and reduced, for the same reason as Label.
Flickable {
    id: root

    readonly property alias field: input
    property alias readOnly: input.readOnly
    property string label: ""
    property string placeholder: ""
    property real size: Theme.f2
    property real leading: 1.5
    property bool fixedWidth: false
    property bool wraps: true
    property real verticalPadding: 0
    property real sidePadding: 0
    // Of each line, for the blocks of the document, in percent of the natural height of the font.
    readonly property real lineHeight: 100 * leading * input.renderedSize / Math.ceil(metrics.height)
    // The page of a computer keyboard, without losing the place.
    readonly property real page: Math.max(leading * size, height - 2 * leading * size)

    // Only as much as it takes to see where the person writes.
    function reveal() {
        const cursor = input.cursorRectangle
        const line = leading * size
        const top = input.y + cursor.y * input.reduction
        const bottom = top + cursor.height * input.reduction
        const start = input.x + cursor.x * input.reduction
        // The first and the last lines come with the room around them.
        const above = top - line < verticalPadding ? top : line / 2
        const below = bottom + line > contentHeight - verticalPadding ? contentHeight - bottom : line / 2
        contentY = Math.max(0, Math.min(Math.max(0, contentHeight - height), Math.max(bottom + below - height, Math.min(contentY, top - above))))
        contentX = Math.max(0, Math.min(Math.max(0, contentWidth - width), Math.max(start + sidePadding - width, Math.min(contentX, start - sidePadding))))
    }
    // So that this part is in the middle.
    function center(from, to) {
        input.select(from, to)
        const place = input.positionToRectangle(from)
        contentY = Math.max(0, Math.min(Math.max(0, contentHeight - height), input.y + place.y * input.reduction - height / 2))
        reveal()
    }
    function turnPage(by, selects) {
        const cursor = input.cursorRectangle
        const place = input.positionAt(cursor.x, cursor.y + cursor.height / 2 + by * page / input.reduction)
        if (selects) {
            input.moveCursorSelection(place)
        } else {
            input.cursorPosition = place
        }
    }

    contentWidth: wraps ? width : Math.max(width, input.contentWidth * input.reduction + 2 * sidePadding)
    contentHeight: Math.max(height, input.height * input.reduction + 2 * verticalPadding)
    boundsBehavior: Flickable.StopAtBounds
    flickableDirection: Flickable.AutoFlickIfNeeded
    // The wheel and fingers move it, and the button of the mouse selects.
    acceptedButtons: Qt.NoButton
    clip: true
    onHeightChanged: reveal()

    FontMetrics {
        id: metrics

        font: input.font
    }
    // The room around the text is of the text too.
    MouseArea {
        width: root.contentWidth
        height: root.contentHeight
        cursorShape: Qt.IBeamCursor
        acceptedButtons: Qt.LeftButton | Qt.RightButton
        onPressed: mouse => {
            const place = mapToItem(input, mouse.x, mouse.y)
            if (mouse.button === Qt.RightButton) {
                options.openAt(place.x, place.y)
                return
            }
            input.forceActiveFocus(Qt.MouseFocusReason)
            input.cursorPosition = input.positionAt(place.x, place.y)
        }
        onPositionChanged: mouse => {
            if (pressedButtons & Qt.LeftButton) {
                const place = mapToItem(input, mouse.x, mouse.y)
                input.moveCursorSelection(input.positionAt(place.x, place.y))
            }
        }
    }
    Label {
        x: root.sidePadding
        y: root.verticalPadding
        width: root.width - 2 * root.sidePadding
        height: root.leading * root.size
        visible: input.length === 0 && input.preeditText === ""
        text: root.placeholder
        size: root.size
        color: Theme.ink3
        elide: Text.ElideRight
        Accessible.ignored: true
    }
    T.TextArea {
        id: input

        readonly property int renderedSize: Math.round(root.size * 2)
        readonly property real reduction: root.size / renderedSize
        property alias isInMenu: options.isOpen

        x: root.sidePadding
        // A browser puts half of the space between the lines over the first one, and Qt puts all of it under each one.
        y: root.verticalPadding + (root.leading * renderedSize - metrics.height) / 2 * reduction
        width: (root.contentWidth - 2 * root.sidePadding) / reduction
        height: contentHeight
        scale: reduction
        transformOrigin: Item.TopLeft
        focus: true
        textFormat: TextEdit.PlainText
        wrapMode: root.wraps ? TextEdit.Wrap : TextEdit.NoWrap
        color: Theme.ink
        selectionColor: Theme.accent
        selectedTextColor: Theme.accentInk
        selectByMouse: true
        // What a person looked for is still seen while they write the next thing to look for.
        persistentSelection: true
        font.family: root.fixedWidth ? Theme.monoFontFamily : Theme.fontFamily
        font.pixelSize: renderedSize
        font.variableAxes: ({
                wght: 400
            })
        font.hintingPreference: Font.PreferNoHinting
        tabStopDistance: 4 * space.advanceWidth
        cursorDelegate: TextCursor { field: input }
        Accessible.name: root.label

        onCursorRectangleChanged: {
            if (activeFocus) {
                root.reveal()
            }
        }
        onPressed: event => {
            if (event.button === Qt.RightButton) {
                options.openAt(event.x, event.y)
            }
        }
        Keys.onMenuPressed: options.openHere()
        // Shift and Tab leave the text.
        Keys.onTabPressed: event => {
            event.accepted = !readOnly
            if (!readOnly) {
                if (selectedText !== "") {
                    remove(selectionStart, selectionEnd)
                }
                insert(cursorPosition, "    ")
            }
        }
        Keys.onPressed: event => {
            const by = event.key === Qt.Key_PageDown ? 1 : event.key === Qt.Key_PageUp ? -1 : 0
            // Qt would write another sign for it, which other programs do not take for the end of a line.
            const breaks = !readOnly && (event.key === Qt.Key_Return || event.key === Qt.Key_Enter) && event.modifiers & Qt.ShiftModifier
            event.accepted = by !== 0 || breaks
            if (by !== 0) {
                root.turnPage(by, event.modifiers & Qt.ShiftModifier)
            } else if (breaks) {
                if (selectedText !== "") {
                    remove(selectionStart, selectionEnd)
                }
                insert(cursorPosition, "\n")
            }
        }

        TextMetrics {
            id: space

            font: input.font
            text: " "
        }
        FieldMenu {
            id: options

            field: input
        }
    }
    ScrollBar {
        parent: root
        x: root.width - width
        height: root.height
        orientation: Qt.Vertical
        near: hover.hovered
        size: root.visibleArea.heightRatio
        position: root.visibleArea.yPosition
        onPositionChanged: {
            if (pressed) {
                root.contentY = position * root.contentHeight
            }
        }
    }
    ScrollBar {
        parent: root
        y: root.height - height
        width: root.width
        orientation: Qt.Horizontal
        near: hover.hovered
        size: root.visibleArea.widthRatio
        position: root.visibleArea.xPosition
        onPositionChanged: {
            if (pressed) {
                root.contentX = position * root.contentWidth
            }
        }
    }
    HoverHandler { id: hover }
}
