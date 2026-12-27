import QtQuick
import QtTest
import Orla

TestCase {
    id: suite

    name: "Controls"
    when: windowShown
    width: 700
    height: 500
    visible: true

    Component { id: buttonType; Button { text: "Salvar" } }
    Component { id: iconButtonType; IconButton { text: "Procurar"; symbol: "search" } }
    Component { id: switchType; Switch { text: "Wi-Fi" } }
    Component { id: sliderType; Slider { label: "Volume"; to: 100; stepSize: 5 } }
    Component { id: fieldType; TextField { label: "Nome" } }
    Component { id: searchType; SearchField { label: "Procurar um ajuste"; placeholder: "Procurar um ajuste" } }
    Component { id: segmentsType; SegmentedControl { label: "Tema"; options: ["Claro", "Escuro", "Hora"] } }
    Component { id: sideItemType; SideItem { text: "Documentos"; symbol: "folder" } }
    Component { id: groupType; SettingsGroup { width: 430 } }
    Component { id: rowType; SettingsRow { title: "Alto contraste"; note: "Linhas e textos mais fortes" } }
    Component { id: sheetType; ContentSheet { width: 200; height: 100 } }
    Component { id: spyType; SignalSpy {} }
    Component { id: faceType; AccountFace { name: "Marina" } }
    Component { id: columnType
        TextColumn {
            id: column

            property var names: ["a", "b"]

            width: 100
            spacing: 2
            Label { text: "first"; leading: 1; size: 10.4 }
            Repeater {
                model: column.names
                Label { required property string modelData; text: modelData; leading: 1; size: 10.4 }
            }
            Label { text: "last"; leading: 1; size: 10.4 }
        }
    }
    Component { id: windowType
        Window {
            id: win

            property alias first: one
            property alias second: two
            // It may go away.
            property alias hasThird: three.active
            property alias third: three.item
            width: 300
            height: 100
            visible: true
            FocusKeeper { window: one.Window.window }
            Row {
                Button { id: one; text: "a" }
                Button { id: two; text: "b" }
                Loader { id: three; sourceComponent: Button { text: "c" } }
            }
        }
    }
    Component { id: formType
        Column {
            property alias first: first
            property alias segments: segments
            property alias last: last
            Button { id: first; text: "a" }
            SegmentedControl { id: segments; label: "b"; options: ["x", "y", "z"]; currentIndex: 1 }
            TextField { id: last; label: "c" }
        }
    }

    function init() {
        Theme.motionRequested = false
        mouseMove(suite, width - 1, height - 1)
    }

    function cleanup() {
        for (const [name, value] of [["dark", false], ["highContrast", false], ["textScale", 100], ["strongFocus", false], ["powerSaving", false]]) {
            Theme[name] = value
        }
    }

    function make(type, properties) {
        const item = createTemporaryObject(type, suite, properties || {})
        verify(item)
        return item
    }

    function spyOn(target, signalName) {
        return createTemporaryObject(spyType, suite, { target: target, signalName: signalName })
    }

    // Every descendant that satisfies the condition.
    function descendants(item, condition) {
        let found = []
        for (const child of item.children) {
            if (condition(child)) {
                found.push(child)
            }
            found = found.concat(descendants(child, condition))
        }
        return found
    }

    function rings(item) {
        return descendants(item, child => child instanceof FocusRing && child.visible)
    }

    // The item that has the keyboard, inside controls made of more than one item.
    function focused() {
        return suite.Window.activeFocusItem
    }

    function test_pressedByMouseAndKeyboard_data() {
        return [
            { tag: "button", type: buttonType },
            { tag: "icon button", type: iconButtonType },
            { tag: "side item", type: sideItemType },
            { tag: "switch", type: switchType }
        ]
    }

    function test_pressedByMouseAndKeyboard(data) {
        const control = make(data.type)
        const spy = spyOn(control, "clicked")
        mouseClick(control)
        compare(spy.count, 1)
        control.forceActiveFocus(Qt.TabFocusReason)
        keyClick(Qt.Key_Space)
        compare(spy.count, 2)
        keyClick(Qt.Key_Return)
        compare(spy.count, 3)
        keyClick(Qt.Key_Enter)
        compare(spy.count, 4)
        verify(reader.activate(control))
        compare(spy.count, 5)
        control.enabled = false
        mouseClick(control)
        compare(spy.count, 5)
    }

    function test_nameRoleAndState_data() {
        return [
            { tag: "button", type: buttonType, role: "Button", label: "Salvar" },
            { tag: "icon button", type: iconButtonType, role: "Button", label: "Procurar" },
            { tag: "switch", type: switchType, role: "Switch", label: "Wi-Fi" },
            { tag: "slider", type: sliderType, role: "Slider", label: "Volume" },
            { tag: "segments", type: segmentsType, role: "Grouping", label: "Tema" },
            { tag: "side item", type: sideItemType, role: "ListItem", label: "Documentos" }
        ]
    }

    function test_nameRoleAndState(data) {
        const control = make(data.type)
        const seen = reader.read(control)
        compare(seen.role, data.role)
        compare(seen.name, data.label)
        verify(!seen.disabled)
        control.enabled = false
        verify(reader.read(control).disabled)
    }

    function test_focusIsVisibleOnlyFromTheKeyboard_data() {
        return [
            { tag: "button", type: buttonType },
            { tag: "icon button", type: iconButtonType },
            { tag: "switch", type: switchType },
            { tag: "slider", type: sliderType },
            { tag: "side item", type: sideItemType }
        ]
    }

    function test_focusIsVisibleOnlyFromTheKeyboard(data) {
        const control = make(data.type)
        compare(rings(control).length, 0)
        control.forceActiveFocus(Qt.TabFocusReason)
        compare(rings(control).length, 1)
        compare(rings(control)[0].border.width, 2)
        Theme.strongFocus = true
        compare(rings(control)[0].border.width, 3)
    }

    // As :focus-visible of the browsers, when another window had the keyboard in the meantime.
    function test_ringComesBackWithTheWindow() {
        const window = createTemporaryObject(windowType, suite)
        const other = createTemporaryObject(windowType, suite)
        // A window is active before its items hear of it.
        const activate = one => {
            one.requestActivate()
            tryVerify(() => one.active && one.activeFocusItem !== null)
        }
        const leaveAndReturn = () => {
            activate(other)
            tryCompare(window, "activeFocusItem", null)
            verify(!window.first.visualFocus && !window.second.visualFocus)
            activate(window)
        }
        activate(other)
        activate(window)
        window.first.forceActiveFocus(Qt.TabFocusReason)
        verify(window.first.visualFocus)
        leaveAndReturn()
        verify(window.first.visualFocus)
        // The pointer took it, and the ring does not come back on its own.
        mouseClick(window.second)
        verify(!window.second.visualFocus)
        leaveAndReturn()
        verify(window.second.activeFocus)
        verify(!window.second.visualFocus)
        // Another control has it now.
        window.first.forceActiveFocus(Qt.TabFocusReason)
        window.second.forceActiveFocus(Qt.OtherFocusReason)
        leaveAndReturn()
        verify(window.second.activeFocus)
        verify(!window.second.visualFocus)
        // The same control, first by the keyboard and then without it.
        window.first.forceActiveFocus(Qt.TabFocusReason)
        window.second.forceActiveFocus(Qt.TabFocusReason)
        window.first.forceActiveFocus(Qt.OtherFocusReason)
        leaveAndReturn()
        verify(!window.first.visualFocus)
        // The control is gone meanwhile, and another one takes its place.
        for (const reason of [Qt.TabFocusReason, Qt.OtherFocusReason]) {
            window.hasThird = true
            window.third.forceActiveFocus(reason)
            activate(other)
            tryCompare(window, "activeFocusItem", null)
            window.first.forceActiveFocus(Qt.ActiveWindowFocusReason)
            window.hasThird = false
            wait(0)
            activate(window)
            verify(window.first.activeFocus)
            compare(window.first.visualFocus, reason === Qt.TabFocusReason)
        }
        // It closed and opens again, now perhaps with the pointer.
        window.first.forceActiveFocus(Qt.TabFocusReason)
        window.visible = false
        activate(other)
        window.visible = true
        activate(window)
        verify(window.first.activeFocus)
        verify(!window.first.visualFocus)
    }
    function test_strongFocusShowsTheRingAfterAClick_data() {
        return test_focusIsVisibleOnlyFromTheKeyboard_data().concat([
            { tag: "segments", type: segmentsType }, { tag: "field", type: fieldType }, { tag: "search", type: searchType }
        ])
    }

    // :root[data-ring=on] :focus in design/orla-kit.css: around whatever has the focus, also in the fields.
    function test_strongFocusShowsTheRingAfterAClick(data) {
        const control = make(data.type)
        mouseClick(control)
        verify(control.activeFocus)
        compare(rings(control).length, 0)
        Theme.strongFocus = true
        compare(rings(control).length, 1)
        compare(rings(control)[0].border.width, 3)
        suite.forceActiveFocus()
        compare(rings(control).length, 0)
    }

    function test_pointerTargets_data() {
        return test_nameRoleAndState_data().concat([{ tag: "field", type: fieldType }, { tag: "search", type: searchType }])
    }

    // At least 24 pixels in each direction, also where the drawing is smaller.
    function test_pointerTargets(data) {
        const control = make(data.type, { x: 50, y: 50 })
        const middle = control.width / 2
        verify(control.width >= 24)
        const top = (control.height - 24) / 2
        verify(control.contains(Qt.point(middle, top + .5)))
        verify(control.contains(Qt.point(middle, top + 23.5)))
    }

    function test_switchKeepsItsMeasures() {
        const control = make(switchType)
        verify(!reader.read(control).checked)
        mouseClick(control)
        verify(control.checked)
        verify(reader.read(control).checked)
        compare(control.width, 44)
        compare(control.height, 26)
    }

    function test_sliderByKeyboardAndMouse() {
        const control = make(sliderType, { y: 50, width: 200, value: 50 })
        const spy = spyOn(control, "moved")
        control.forceActiveFocus(Qt.TabFocusReason)
        keyClick(Qt.Key_Right)
        compare(control.value, 55)
        keyClick(Qt.Key_Left)
        keyClick(Qt.Key_Left)
        compare(control.value, 45)
        compare(reader.read(control).value, 45)
        compare(spy.count, 3)
        mouseClick(control, 199, 12)
        compare(control.value, 100)
        // Above the 22 pixels of the drawing, in the extra area for the pointer.
        mouseClick(control, 1, 0)
        compare(control.value, 0)
    }

    function test_segmentsChangeWithArrows() {
        const control = make(segmentsType, { currentIndex: 1 })
        const spy = spyOn(control, "activated")
        control.forceActiveFocus(Qt.TabFocusReason)
        compare(reader.read(focused()).name, "Escuro")
        compare(reader.read(focused()).role, "RadioButton")
        verify(reader.read(focused()).checked)
        compare(rings(control).length, 1)
        keyClick(Qt.Key_Right)
        compare(control.currentIndex, 2)
        compare(reader.read(focused()).name, "Hora")
        keyClick(Qt.Key_Right)
        compare(control.currentIndex, 2)
        keyClick(Qt.Key_Left)
        keyClick(Qt.Key_Left)
        keyClick(Qt.Key_Left)
        compare(control.currentIndex, 0)
        compare(spy.count, 3)
        mouseClick(control, control.width - 20, control.height / 2)
        compare(control.currentIndex, 2)
        compare(spy.count, 4)
        // Choosing it again, or a change by the program, is not a choice of the person.
        mouseClick(control, control.width - 20, control.height / 2)
        control.currentIndex = 0
        compare(spy.count, 4)
    }

    function test_tabVisitsEachControlOnce() {
        const form = make(formType)
        form.first.forceActiveFocus(Qt.TabFocusReason)
        keyClick(Qt.Key_Tab)
        compare(reader.read(focused()).name, "y")
        keyClick(Qt.Key_Tab)
        compare(reader.read(focused()).name, "c")
        keyClick(Qt.Key_Backtab)
        compare(reader.read(focused()).name, "y")
        keyClick(Qt.Key_Backtab)
        compare(reader.read(focused()).name, "a")
    }

    function test_fieldEdits() {
        const field = make(fieldType, { placeholder: "Nome da rede" })
        const edited = spyOn(field, "edited")
        const accepted = spyOn(field, "accepted")
        mouseClick(field)
        for (const letter of "orla") {
            keyClick(letter)
        }
        compare(field.text, "orla")
        compare(edited.count, 4)
        keyClick(Qt.Key_Return)
        compare(accepted.count, 1)
        const seen = reader.read(focused())
        compare(seen.role, "EditableText")
        compare(seen.name, "Nome")
        compare(seen.content, "orla")
        field.selectAll()
        compare(field.selectedText, "orla")
        field.clear()
        compare(field.text, "")
    }

    function test_fieldCopiesAndPastes() {
        const field = make(fieldType, { text: "orla" })
        const other = make(fieldType, { y: 100 })
        field.forceActiveFocus()
        keySequence(StandardKey.SelectAll)
        keySequence(StandardKey.Copy)
        other.forceActiveFocus()
        keySequence(StandardKey.Paste)
        compare(other.text, "orla")
        keySequence(StandardKey.Undo)
        compare(other.text, "")
        field.forceActiveFocus()
        keySequence(StandardKey.SelectAll) // Leaving the field took the selection away.
        keySequence(StandardKey.Cut)
        compare(field.text, "")
    }

    function test_fieldSelectsByMouse() {
        const field = make(fieldType, { width: 200, text: "orla" })
        mousePress(field, 13, 18)
        mouseMove(field, 60, 18, -1, Qt.LeftButton)
        mouseMove(field, 100, 18, -1, Qt.LeftButton)
        mouseRelease(field, 100, 18)
        compare(field.selectedText, "orla")
    }

    // The margins around the text belong to the field too.
    function test_clickBesideTheTextFocusesTheField() {
        const search = make(searchType, { width: 200, text: "som" })
        for (const [x, position] of [[4, 0], [196, 3]]) {
            suite.forceActiveFocus()
            mouseClick(search, x, 18)
            verify(search.activeFocus)
            compare(focused().cursorPosition, position)
        }
    }

    function test_fieldShowsTheError() {
        const field = make(fieldType, { text: "orla" })
        compare(field.implicitHeight, 36)
        field.error = "Este nome já está em uso."
        verify(field.implicitHeight > 36 + 7)
        field.forceActiveFocus()
        compare(reader.read(focused()).description, "Este nome já está em uso.")
        const message = descendants(field, child => child instanceof Label && child.text === field.error)[0]
        compare(message.color, Theme.danger)
        compare(reader.read(message).role, "AlertMessage")
    }

    function test_escapeEmptiesTheSearch() {
        const search = make(searchType)
        const edited = spyOn(search, "edited")
        search.forceActiveFocus()
        keyClick("a")
        compare(search.text, "a")
        keyClick(Qt.Key_Escape)
        compare(search.text, "")
        compare(edited.count, 2)
        keyClick(Qt.Key_Escape)
        compare(edited.count, 2)
    }

    function test_rowPutsTheControlUnderTheTextsWhenNarrow() {
        const group = make(groupType)
        const row = createTemporaryObject(rowType, null)
        group.rows.push(row)
        row.control.push(createTemporaryObject(buttonType, null, { text: "Salvar como estilo", width: 170 }))
        const button = descendants(row, child => child instanceof Button)[0]
        tryCompare(row, "stacked", false)
        const texts = descendants(row, child => child instanceof Label && child.text === row.title)[0]
        verify(button.mapToItem(group, 0, 0).x + button.width <= group.width - 15 + .5)
        group.width = 300
        tryCompare(row, "stacked", true)
        tryVerify(() => button.mapToItem(group, 0, 0).y >= texts.mapToItem(group, 0, texts.height).y)
        tryVerify(() => group.height >= button.mapToItem(group, 0, button.height).y)
    }

    // .row>.grow>b and .row>.grow>span. Too little of the picture for the visual comparison to notice.
    function test_rowTextsHaveTheirColors() {
        const row = make(rowType, { width: 400 })
        const text = content => descendants(row, child => child instanceof Label && child.text === content)[0]
        compare(text(row.title).color, Theme.ink)
        compare(text(row.title).weight, 550)
        compare(text(row.note).color, Theme.ink3)
        compare(text(row.note).size, Theme.f1)
    }

    function test_onlyRowsBeforeTheLastHaveALine() {
        const group = make(groupType)
        const rows = [0, 1].map(() => createTemporaryObject(rowType, null))
        rows.forEach(row => group.rows.push(row))
        tryCompare(rows[1], "last", true)
        verify(!rows[0].last)
        compare(group.implicitHeight, 2 * 54 + 6)
    }

    function test_sheetClipsAndFills() {
        const sheet = make(sheetType)
        const child = createTemporaryObject(buttonType, null)
        sheet.content.push(child)
        verify(child.parent.clip)
        compare(child.parent.width, 200)
        compare(child.parent.color, Theme.sheet)
    }

    function test_largeTextFits_data() {
        const kinds = [
            { tag: "button", type: buttonType }, { tag: "segments", type: segmentsType },
            { tag: "side item", type: sideItemType }, { tag: "field", type: fieldType, settings: { text: "Orla" } }
        ]
        return [].concat(...kinds.map(kind => [85, 100, 135].map(scale => Object.assign({}, kind, { tag: `${kind.tag}, ${scale}%`, scale: scale }))))
    }

    // No label is cut or taller than its control.
    function test_largeTextFits(data) {
        Theme.textScale = data.scale
        const control = make(data.type, data.settings)
        for (const label of descendants(control, child => child instanceof Label && child.visible)) {
            verify(!label.truncated, label.text)
            const top = label.mapToItem(control, 0, 0).y
            verify(top >= 0 && top + label.implicitHeight <= control.height, `${label.text}: ${top}, ${label.implicitHeight}`)
        }
    }

    // Whatever the fraction of a pixel that the rounding of the width takes.
    function test_buttonNeverCutsItsText() {
        const control = make(buttonType)
        const label = descendants(control, child => child instanceof Label)[0]
        for (const text of ["Ok", "Cancelar", "Apagar", "Nova pasta", "Salvar como estilo", "Reiniciar", "Sair"]) {
            for (const scale of [85, 90, 95, 100, 105, 110, 115, 120, 125, 130, 135]) {
                Theme.textScale = scale
                control.text = text
                compare(control.width, Math.round(control.width))
                verify(!label.truncated, `${text}, ${scale}%`)
            }
        }
    }

    function test_faceOfAnAccount() {
        const letter = face => descendants(face, child => child instanceof Text && child.visible).map(text => text.text)
        for (const [name, expected] of [["marina prado", "M"], ["  élio", "É"], ["𝒜na", "𝒜"], ["", ""]]) {
            compare(letter(make(faceType, { name: name })), [expected])
        }
        verify(Qt.colorEqual(make(faceType, { accent: "coral" }).color, Theme.accents.coral.light))
        // What a newer version wrote is not known here.
        verify(Qt.colorEqual(make(faceType, { accent: "roxo" }).color, Theme.accents.mare.light))
        const symbol = make(faceType, { symbol: "fSail" })
        compare(letter(symbol), [])
        symbol.picture = Qt.resolvedUrl("../../design/img/serra-l.jpg")
        tryVerify(() => symbol.pictured)
        compare(descendants(symbol, child => child instanceof Icon && child.visible).length, 0)
        // Without its file it is still somebody.
        ignoreWarning(/Cannot open/)
        const lost = make(faceType, { picture: Qt.resolvedUrl("nobody.jpg") })
        tryVerify(() => lost.complete && !lost.pictured)
        compare(letter(lost), ["M"])
    }

    function test_motionCanBeTurnedOff() {
        const control = make(switchType)
        const knob = descendants(control, child => child.width === 20 && child.height === 20)[0]
        compare(knob.x, 3)
        control.checked = true
        compare(knob.x, 21)
        Theme.motionRequested = true
        control.checked = false
        verify(knob.x > 3)
        tryCompare(knob, "x", 3)
        Theme.powerSaving = true
        control.checked = true
        compare(knob.x, 21)
    }

    // Every text and symbol takes its color from the theme again when the theme changes.
    function test_themeChangesAtOnce() {
        const control = make(sideItemType, { checked: true })
        const label = descendants(control, child => child instanceof Label)[0]
        const before = String(label.color)
        Theme.dark = true
        verify(String(label.color) !== before)
        compare(label.color, Theme.ink)
    }
    // One below the other in the order of the source, also those of a repeater that come later.
    function test_columnKeepsTheOrder() {
        const column = createTemporaryObject(columnType, suite)
        const found = () => Array.from(column.children).filter(item => item instanceof Label).sort((a, b) => a.y - b.y)
        const check = names => {
            compare(found().map(label => label.text), names)
            compare(found().map(label => label.y), names.map((name, i) => Math.round(i * 12.4)))
            fuzzyCompare(column.exactHeight, names.length * 12.4 - 2, .001)
        }
        check(["first", "a", "b", "last"])
        for (const names of [["c"], ["c", "d", "e"], [], ["f"], ["g", "h"]]) {
            column.names = names
            tryVerify(() => found().length === names.length + 2)
            check(["first", ...names, "last"])
        }
    }
}
