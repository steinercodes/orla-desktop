import QtQuick
import QtQuick.Templates as T
import QtTest
import Orla

// The fields where a person writes, and the menu that each one has: spec 0029.
TestCase {
    id: suite

    name: "Fields"
    when: windowShown
    width: 500
    height: 400
    visible: true

    TextField {
        id: line

        x: 20
        y: 20
        width: 200
        label: "Name"
    }
    TextField {
        id: password

        x: 240
        y: 20
        width: 200
        label: "Password"
        secret: true
    }
    TextArea {
        id: page

        x: 20
        y: 80
        width: 400
        height: 200
        size: 16
        leading: 1.65
        verticalPadding: 24
        sidePadding: 24
        label: "Text"
        placeholder: "Write"
    }

    function init() {
        failOnWarning(/.?/)
        Theme.motionRequested = false
        page.readOnly = false
        page.wraps = true
        page.field.clear()
        line.clear()
        password.clear()
        page.field.forceActiveFocus()
    }
    function cleanup() {
        for (let i = 0; i < 5 && lines().length > 0; ++i) {
            keyClick(Qt.Key_Escape)
        }
        tryVerify(() => lines().length === 0)
    }
    function descendants(item, condition) {
        let found = []
        for (const child of item.children) {
            if (child.visible) {
                found = found.concat(condition(child) ? [child] : [], descendants(child, condition))
            }
        }
        return found
    }
    function lines() {
        return descendants(suite.T.Overlay.overlay, item => item instanceof MenuItemButton)
    }
    function able() {
        return lines().filter(item => item.enabled).map(item => item.text)
    }
    function choose(text) {
        waitForRendering(suite)
        mouseClick(lines().find(item => item.text === text))
        tryVerify(() => lines().length === 0)
    }
    function input(field) {
        return descendants(field, item => item instanceof TextLine)[0]
    }
    function copy(text) {
        line.text = text
        input(line).forceActiveFocus()
        line.selectAll()
        keyClick(Qt.Key_C, Qt.ControlModifier)
        line.clear()
    }

    function test_lineMenu() {
        copy("wave")
        mouseClick(line, 50, 18, Qt.RightButton)
        verify(input(line).activeFocus || input(line).isInMenu)
        compare(lines().map(item => item.text), ["Desfazer", "Recortar", "Copiar", "Colar", "Selecionar tudo"])
        compare(able().includes("Colar"), true)
        compare(able().includes("Copiar"), false)
        choose("Colar")
        compare(line.text, "wave")
        verify(input(line).activeFocus)
        mouseClick(line, 50, 18, Qt.RightButton)
        choose("Selecionar tudo")
        compare(line.selectedText, "wave")
        // The selection stays under the pointer.
        mouseClick(line, 20, 18, Qt.RightButton)
        compare(line.selectedText, "wave")
        choose("Recortar")
        compare(line.text, "")
        mouseClick(line, 50, 18, Qt.RightButton)
        choose("Desfazer")
        compare(line.text, "wave")
    }
    function test_byKeyboard() {
        copy("wave")
        keyClick(Qt.Key_Menu)
        tryVerify(() => lines().length === 5)
        const chosen = () => lines().find(item => item.activeFocus)?.text
        // The first one that can do something.
        compare(chosen(), able()[0])
        keyClick(Qt.Key_Escape)
        verify(input(line).activeFocus)
        keyClick(Qt.Key_Menu)
        const seen = [chosen()]
        while (seen.length < able().length) {
            keyClick(Qt.Key_Down)
            seen.push(chosen())
        }
        compare(seen, able())
        while (seen.length < 20 && chosen() !== "Colar") {
            keyClick(Qt.Key_Down)
            seen.push(chosen())
        }
        keyClick(Qt.Key_Return)
        compare(line.text, "wave")
        verify(input(line).activeFocus)
    }
    // Nobody takes a password with it, neither while it can be seen for a moment by its person.
    function test_password() {
        copy("wave")
        password.text = "secret"
        mouseClick(password, 50, 18, Qt.RightButton)
        choose("Selecionar tudo")
        mouseClick(password, 20, 18, Qt.RightButton)
        verify(!able().includes("Copiar") && !able().includes("Recortar"), able())
        verify(able().includes("Colar"))
        choose("Colar")
        compare(password.text, "wave")
    }
    function test_onlyToRead() {
        page.field.text = "a wave"
        page.readOnly = true
        page.field.select(2, 6)
        const place = page.field.positionToRectangle(4)
        const at = page.field.mapToItem(page, place.x, place.y + place.height / 2)
        mouseClick(page, at.x, at.y, Qt.RightButton)
        compare(able().filter(name => name !== "Desfazer"), ["Copiar", "Selecionar tudo"])
        choose("Copiar")
        compare(page.field.selectedText, "wave")
        mouseClick(line, 50, 18, Qt.RightButton)
        choose("Colar")
        compare(line.text, "wave")
    }

    // The empty room around the text is of the text.
    function test_areaByPointer() {
        page.field.text = "one\ntwo\nthree"
        mouseClick(page, 390, 190)
        compare(page.field.cursorPosition, page.field.length)
        mouseClick(page, 4, 4)
        compare(page.field.cursorPosition, 0)
        verify(page.field.activeFocus)
        mousePress(page, 4, 4)
        mouseMove(page, 200, 100)
        mouseMove(page, 395, 195)
        mouseRelease(page, 395, 195)
        compare(page.field.selectedText, page.field.getText(0, page.field.length))
        // Out of what is selected, the menu goes to where the pointer is.
        page.field.select(0, 3)
        mouseClick(page, 390, 190, Qt.RightButton)
        compare(page.field.selectedText, "")
        compare(page.field.cursorPosition, page.field.length)
        keyClick(Qt.Key_Escape)
    }
    function test_areaByKeyboard() {
        verify(descendants(page, item => item instanceof Label && item.text === "Write").length === 1)
        keyClick(Qt.Key_A)
        verify(descendants(page, item => item instanceof Label && item.text === "Write").length === 0)
        keyClick(Qt.Key_Tab)
        compare(page.field.text, "a    ")
        keyClick(Qt.Key_A, Qt.ControlModifier)
        keyClick(Qt.Key_Tab)
        compare(page.field.text, "    ")
        keyClick(Qt.Key_Return, Qt.ShiftModifier)
        compare(page.field.text, "    \n")
        page.field.text = "line\n".repeat(100)
        page.field.cursorPosition = 0
        compare(page.contentY, 0)
        keyClick(Qt.Key_PageDown)
        verify(page.contentY > 0)
        const place = page.field.cursorPosition
        verify(place > 0)
        // Always in sight, with the line after it.
        for (let i = 0; i < 30; ++i) {
            keyClick(Qt.Key_Down)
            const cursor = page.field.mapToItem(page, 0, page.field.cursorRectangle.y).y
            verify(cursor >= 0 && cursor + page.leading * page.size <= page.height + 1, `the cursor is at ${cursor}`)
        }
        keyClick(Qt.Key_End, Qt.ControlModifier)
        fuzzyCompare(page.contentY, page.contentHeight - page.height, .5)
        keyClick(Qt.Key_Home, Qt.ControlModifier)
        compare(page.contentY, 0)
        keyClick(Qt.Key_PageDown, Qt.ShiftModifier)
        compare(page.field.selectionStart, 0)
        verify(page.field.selectionEnd > 0)
    }
    function test_wheel() {
        page.field.text = "line\n".repeat(100)
        page.field.cursorPosition = 0
        mouseWheel(page, 100, 100, 0, -240)
        tryVerify(() => page.contentY > 40)
        // Only the sight moves.
        compare(page.field.cursorPosition, 0)
        page.contentY = 0
    }
    function test_longLines() {
        page.wraps = false
        page.field.text = "word ".repeat(100)
        verify(page.contentWidth > 2 * page.width)
        page.field.cursorPosition = page.field.length
        verify(page.contentX > page.width)
        page.field.cursorPosition = 0
        compare(page.contentX, 0)
        page.wraps = true
        compare(page.contentWidth, page.width)
    }
}
