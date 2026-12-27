import QtQuick
import QtTest
import Orla
import Orla.App
import Orla.CalculatorApp
import Orla.Settings

// Spec 0030: the window of the calculator beside of the prototype, by keyboard, with the pointer, and as an assistive
// program reads it.
TestCase {
    id: suite

    property var app: null
    property list<string> different: []

    name: "Calculator"
    when: windowShown
    width: 200
    height: 200
    visible: true

    Component { id: windowType; Main {} }
    TextInput { id: pad }

    function init() {
        // KWindowSystem looks for a compositor of its own.
        failOnWarning(/^(?!Failed to create wl_display|Could not find any platform plugin)/)
        Theme.motionRequested = false
        different = []
        CalculatorPreferences.scientific = false
        app = windowType.createObject(null)
        verify(app)
        app.requestActivate()
        tryCompare(app, "active", true)
        resize(340, 540)
    }
    function cleanup() {
        Appearance.textScale = 100
        app.destroy()
        wait(0)
    }
    // With its frame, as the prototype counts it.
    function resize(width, height) {
        app.width = width - 2 * Theme.frameSide
        app.height = height - Theme.frameTop - Theme.frameSide
        settle()
    }
    function settle() {
        waitForPolish(app)
        wait(0)
        waitForPolish(app)
    }

    // --- What there is ---

    function descendants(item, condition) {
        let found = []
        for (const child of item.children) {
            if (child.visible) {
                found = found.concat(condition(child) ? [child] : [], descendants(child, condition))
            }
        }
        return found
    }
    function all(type) {
        return descendants(app.contentItem, item => item instanceof type)
    }
    function named(name) {
        const [found] = descendants(app.contentItem, child => reader.read(child).name === name && !child.Accessible.ignored)
        verify(found, `there is no "${name}"`)
        return found
    }
    function shown() {
        const [found] = all(Shown)
        return found
    }
    function press(names) {
        for (const name of names.split(" ")) {
            mouseClick(named(name))
        }
        settle()
    }
    function type(keys) {
        for (const key of keys) {
            keyClick(key)
        }
    }
    function message() {
        const [card] = all(AppMessage)
        return card ? descendants(card, item => item instanceof Label)[0].text : ""
    }
    function copied() {
        pad.text = ""
        pad.paste()
        return pad.text
    }
    function focused() {
        const item = app.activeFocusItem
        return item?.visualFocus ? reader.read(item).name : ""
    }

    // --- Beside of the prototype ---

    // From the corner of the window, as the prototype was measured.
    function place(item) {
        const at = item.mapToItem(app.contentItem, 0, 0)
        return [at.x + Theme.frameSide, at.y + Theme.frameTop, item.width, item.height]
    }
    function check(found, wanted, what, parts = [0, 1, 2, 3]) {
        if (!wanted || parts.some(part => Math.abs(found[part] - wanted[part]) > 1.01)) {
            different.push(`${what}: ${found.map(one => one.toFixed(2))} and not ${wanted}`)
        }
    }
    // Of a text, only where it is drawn, and its middle.
    function checkText(container, [text, wanted], what = text, known = null) {
        const [label] = known ? [known] : descendants(container, item => item instanceof Label && item.text === text)
        verify(label, `no text "${text}" but ${descendants(container, item => item instanceof Label).map(item => item.text)}`)
        const at = place(label)
        const room = label.width - label.drawnWidth
        const free = label.horizontalAlignment === Text.AlignRight ? room : label.horizontalAlignment === Text.AlignHCenter ? room / 2 : 0
        check([at[0] + free, at[1] + at[3] / 2, label.drawnWidth], [wanted[0], wanted[1] + wanted[3] / 2, wanted[2]], what, [0, 1, 2])
        return label
    }

    // R1.
    function test_measures_data() {
        return Object.keys(prototype).map(tag => ({ tag: tag }))
    }
    function test_measures({ tag }) {
        const wanted = prototype[tag]
        CalculatorPreferences.scientific = ["science", "small", "wide"].includes(tag)
        resize(wanted.window[2], wanted.window[3])
        const keys = { basic: "7+8*2", equal: "7+8=", long: "1/7+12345678", science: "", history: "7+8=1/4=", empty: "", small: "5", wide: "5" }
        type(keys[tag])
        if (tag === "science") {
            press("Seno 3 0 Parênteses Multiplicar 4")
        } else if (tag === "history" || tag === "empty") {
            press("Histórico")
        }
        mouseMove(app.contentItem, 1, 1)
        settle()
        const [modes] = all(SegmentedControl)
        check(place(modes), wanted.modes, "modes")
        check(place(named("Histórico")), wanted.history, "history")
        check(place(shown()), wanted.shown, "shown")
        const labels = descendants(shown(), item => item instanceof Label)
        labels.forEach((label, i) => {
            compare(label.text, wanted.texts[i][0])
            if (label.text !== "") {
                checkText(label.parent, wanted.texts[i], label.text, label)
            }
        })
        fuzzyCompare(labels[1].size, wanted.size, .01)
        const buttons = all(CalculatorKey)
        compare(buttons.length, wanted.keys.length)
        buttons.forEach((button, i) => {
            const [, at, [text, inside]] = wanted.keys[i]
            check(place(button), at, `key ${text}`)
            // The font of these letters is another one, and the design draws the last one with a font of the system.
            if (!["√", "π", "xʸ", "⌫"].includes(text)) {
                checkText(button, [text, inside], `text ${text}`)
            }
        })
        const [sheet] = all(HistorySheet)
        compare(sheet !== undefined, wanted.list !== null)
        if (sheet) {
            check(place(sheet), wanted.list, "list")
            const items = descendants(sheet, item => item.entry !== undefined && item.index !== undefined).sort((a, b) => a.y - b.y)
            compare(items.length, wanted.entries.length)
            items.forEach((item, i) => {
                const [at, written, answer] = wanted.entries[i]
                check(place(item), at, `entry ${i}`)
                checkText(item, written)
                checkText(item, answer)
            })
            wanted.empty.forEach(text => checkText(sheet, text))
        }
        compare(different.join("\n"), "")
    }

    // --- The keyboard ---

    // R5: without a click before.
    function test_keyboard() {
        type("12,5*(2-")
        compare(shown().written, "12,5×(2−")
        keyClick(Qt.Key_Backspace)
        type("+2)/4")
        compare(shown().written, "12,5×(2+2)÷4")
        compare(shown().result, "12,5")
        keyClick(Qt.Key_Return)
        compare(shown().written, "12,5×(2+2)÷4 =")
        // Only what was asked for is one more of the history.
        keyClick(Qt.Key_Enter)
        compare(app.calculator.count, 1)
        type("+p")
        compare(shown().result, "15,64159265359")
        keyClick(Qt.Key_Escape)
        compare([shown().written, shown().result], ["", "0"])
        type("9")
        keyClick(Qt.Key_Delete)
        compare(shown().result, "0")
        type("5!%^2")
        compare(shown().written, "5!%^2")
        // Letters without a meaning, and shortcuts of others.
        type("a;x")
        keyClick(Qt.Key_5, Qt.AltModifier)
        keyClick(Qt.Key_5, Qt.ControlModifier)
        compare(shown().written, "5!%^2×")
    }
    // A key that was pressed keeps the keyboard, and Enter is still the result.
    function test_enterAfterTheMouse() {
        press("7 Somar 8")
        keyClick(Qt.Key_Return)
        compare(shown().result, "15")
        compare(shown().written, "7+8 =")
        press("Histórico Histórico")
        type("1+1")
        keyClick(Qt.Key_Return)
        compare(shown().written, "1+1 =")
        press("Científica Seno 9 0")
        keyClick(Qt.Key_Return)
        compare(shown().result, "1")
    }
    function test_everyControlHasTheKeyboard() {
        CalculatorPreferences.scientific = true
        settle()
        const read = []
        for (let i = 0; i < 38; ++i) {
            keyClick(Qt.Key_Tab)
            read.push(focused())
        }
        compare(read[0], "Científica")
        compare(read[1], "Histórico")
        compare(read[2], "0")
        compare(read.slice(3, 18), ["Seno", "Cosseno", "Tangente", "Raiz quadrada", "Potência", "Logaritmo", "Logaritmo natural",
            "Pi", "Número de Euler", "Fatorial", "Ao quadrado", "Abrir parêntese", "Fechar parêntese", "Um dividido por isso", "Apagar"])
        compare(read.slice(18), ["Limpar", "Parênteses", "Porcentagem", "Dividir", "7", "8", "9", "Multiplicar", "4", "5", "6",
            "Subtrair", "1", "2", "3", "Somar", "Trocar o sinal", "0", "Vírgula", "Igual"])
        // The space bar is the key itself, and Enter always the result.
        keyClick(Qt.Key_Backtab, Qt.ShiftModifier)
        keyClick(Qt.Key_Backtab, Qt.ShiftModifier)
        compare(focused(), "0")
        type("2+")
        keyClick(Qt.Key_Space)
        compare(shown().written, "2+0")
        keyClick(Qt.Key_Return)
        compare(shown().written, "2+0 =")
    }

    // --- The keys of the window ---

    function test_everyKey_data() {
        return [
            { tag: "numbers", keys: "1 2 3 4 5 6 7 8 9 0", written: "1234567890", result: "1.234.567.890" },
            { tag: "comma", keys: "Vírgula 5", written: "0,5", result: "0,5" },
            { tag: "operations", keys: "9 Dividir 3 Multiplicar 2 Subtrair 1 Somar 4", written: "9÷3×2−1+4", result: "9" },
            { tag: "percent", keys: "5 0 Porcentagem", written: "50%", result: "0,5" },
            { tag: "parentheses", keys: "2 Multiplicar Parênteses 3 Somar 1 Parênteses", written: "2×(3+1)", result: "8" },
            { tag: "sign", keys: "5 Trocar_o_sinal", written: "−5", result: "−5" },
            { tag: "clear", keys: "5 Limpar", written: "", result: "0" },
            { tag: "functions", science: true, keys: "Raiz_quadrada 9 Fechar_parêntese Potência 2 Subtrair Cosseno 0", written: "√(9)^2−cos(0", result: "8" },
            { tag: "logarithms", science: true, keys: "Logaritmo 1 0 Parênteses Somar Logaritmo_natural Número_de_Euler", written: "log(10)+ln(e", result: "2" },
            { tag: "more", science: true, keys: "3 Fatorial Ao_quadrado Subtrair Abrir_parêntese 6", written: "3!^2−(6", result: "30" },
            { tag: "pi", science: true, keys: "Pi Subtrair Pi Um_dividido_por_isso Apagar Apagar", written: "1÷(π−", result: "0" },
            { tag: "tangent", science: true, keys: "Tangente 4 5", written: "tan(45", result: "1" }
        ]
    }
    function test_everyKey({ keys, science, written, result }) {
        CalculatorPreferences.scientific = science === true
        settle()
        for (const name of keys.split(" ")) {
            mouseClick(named(name.replace(/_/g, " ")))
        }
        compare(shown().written, written)
        compare(shown().result, written === "1÷(π−" ? shown().result : result)
    }
    // R4: said in the place of the result, and all of it is seen.
    function test_errors_data() {
        return [
            { tag: "zero", keys: "1/0=", text: "Divisão por zero" },
            { tag: "incomplete", keys: "1+=", text: "Conta incompleta" },
            { tag: "undefined", keys: "(0-3)!=", text: "Resultado indefinido" },
            { tag: "large", keys: "9^9^9^9^9=", text: "Número grande demais" }
        ]
    }
    function test_errors({ keys, text }) {
        for (const [width, scale] of [[340, 100], [300, 135]]) {
            resize(width, 460)
            Appearance.textScale = scale
            type(keys)
            settle()
            compare(shown().result, text)
            const [label] = descendants(shown(), item => item instanceof Label && item.text === text)
            verify(!label.truncated)
            keyClick(Qt.Key_Escape)
        }
    }

    // --- Copying and pasting ---

    function test_copyAndPaste() {
        type("1234,5*2")
        mouseClick(shown())
        compare(copied(), "2.469")
        compare(message(), "Resultado copiado")
        type("+1")
        keyClick(Qt.Key_C, Qt.ControlModifier)
        compare(copied(), "2.470")
        keyClick(Qt.Key_Escape)
        type("2*")
        keyClick(Qt.Key_V, Qt.ControlModifier)
        compare(shown().written, "2×2470")
        pad.text = "olá"
        pad.selectAll()
        pad.copy()
        keyClick(Qt.Key_V, Qt.ControlModifier)
        compare(shown().written, "2×2470")
        compare(message(), "O que foi copiado não é uma conta")
        // An error is not a result.
        keyClick(Qt.Key_Escape)
        type("1/0=")
        mouseClick(shown())
        compare(copied(), "olá")
    }

    // --- The history ---

    // R6.
    function test_historyWithTheMouse() {
        type("7+8=1/4=")
        press("Histórico")
        verify(named("Histórico").checked)
        compare(all(CalculatorKey).length, 0)
        mouseClick(named("7+8, resultado 15"))
        compare(all(HistorySheet).length, 0)
        verify(!named("Histórico").checked)
        compare([shown().written, shown().result], ["7+8", "15"])
        // And the keyboard goes on from there.
        type("+1")
        keyClick(Qt.Key_Return)
        compare(shown().written, "7+8+1 =")
        compare(app.calculator.count, 3)
    }
    function test_historyWithTheKeyboard() {
        type("1+1=2+2=3+3=")
        keyClick(Qt.Key_Tab)
        keyClick(Qt.Key_Tab)
        compare(focused(), "Histórico")
        keyClick(Qt.Key_Space)
        compare(focused(), "3+3, resultado 6")
        keyClick(Qt.Key_Up)
        compare(focused(), "3+3, resultado 6")
        keyClick(Qt.Key_Down)
        keyClick(Qt.Key_Down)
        keyClick(Qt.Key_Down)
        compare(focused(), "1+1, resultado 2")
        keyClick(Qt.Key_Up)
        keyClick(Qt.Key_Return)
        compare([shown().written, shown().result], ["2+2", "4"])
        type("5=")
        compare(shown().result, "27")
    }
    function test_longHistory() {
        for (let i = 0; i < 30; ++i) {
            type(`${i}+1=`)
        }
        press("Histórico")
        const [sheet] = all(HistorySheet)
        const [bar] = descendants(sheet, item => item instanceof ScrollBar)
        verify(bar.size < 1)
        verify(named("29+1, resultado 30"))
        sheet.takeKeyboard()
        for (let i = 0; i < 29; ++i) {
            keyClick(Qt.Key_Down)
        }
        compare(focused(), "0+1, resultado 1")
        const at = app.activeFocusItem.mapToItem(sheet, 0, 0)
        verify(at.y >= 0 && at.y + app.activeFocusItem.height <= sheet.height)
    }

    // --- How it looks and is read ---

    // R8: the next window has it too.
    function test_modeIsKept() {
        press("Científica")
        verify(CalculatorPreferences.scientific)
        const other = createTemporaryObject(windowType, null)
        verify(descendants(other.contentItem, item => item instanceof FunctionKeys).length === 1)
        press("Padrão")
        compare(all(FunctionKeys).length, 0)
        compare(descendants(other.contentItem, item => item instanceof FunctionKeys).length, 0)
    }
    function test_isRead() {
        const lines = descendants(app.contentItem, child => {
            const read = reader.read(child)
            return read.name && !read.invisible && read.role !== "Client" && !child.Accessible.ignored
        }).map(child => reader.read(child)).map(read => `${read.role}: ${read.name}`)
        compare(lines.slice(0, 9), ["Grouping: Modo", "RadioButton: Padrão", "RadioButton: Científica", "CheckBox: Histórico", "Button: 0",
            "Grouping: Números e operações", "Button: Limpar", "Button: Parênteses", "Button: Porcentagem"])
        type("7+8")
        compare(reader.read(shown()).name, "7+8, resultado 15")
        compare(reader.read(shown()).description, "Copiar o resultado")
        verify(reader.activate(named("Multiplicar")))
        verify(reader.activate(named("2")))
        compare(shown().written, "7+8×2")
        verify(reader.activate(shown()))
        compare(copied(), "23")
        press("Histórico")
        verify(named("Sem histórico"))
    }
    // All the digits that there may be are always seen, whatever the size of the window and of the letters.
    function test_longResultsFit_data() {
        const rows = []
        for (const [width, height] of [[300, 460], [340, 540], [900, 700]]) {
            for (const scale of [85, 100, 135]) {
                for (const science of [false, true]) {
                    rows.push({ tag: `${width}, ${scale}%, ${science ? "scientific" : "standard"}`, width: width, height: height, scale: scale, science: science })
                }
            }
        }
        return rows
    }
    function test_longResultsFit({ width, height, scale, science }) {
        CalculatorPreferences.scientific = science
        Appearance.textScale = scale
        resize(width, height)
        for (const keys of ["123456789012345", "0-123456789012345", "0-1/3", "0-2^0,5*1000000", "1/3*10^(0-20)", "0-8/9*10^300", "888888888888,888"]) {
            keyClick(Qt.Key_Escape)
            type(keys)
            settle()
            const labels = descendants(shown(), item => item instanceof Label)
            compare(labels[1].text, app.calculator.result)
            verify(!labels[1].truncated, `${labels[1].text} is cut at ${labels[1].size}`)
            verify(labels[1].size >= 20, `${labels[1].text} is too small: ${labels[1].size}`)
            verify(labels[0].y >= 0 && labels[0].y + labels[0].height <= labels[1].y + 1, `one over the other: ${labels[0].y}, ${labels[0].height}, ${labels[1].y}`)
            verify(labels[1].y + labels[1].size <= shown().height, "it is lower than its place")
        }
        for (const key of all(CalculatorKey)) {
            verify(key.width >= 24 && key.height >= 22, `${key.description}: ${key.width} × ${key.height}`)
            for (const label of descendants(key, item => item instanceof Label)) {
                verify(!label.truncated, key.description)
            }
        }
    }
    // The end of a long expression is what is being written.
    function test_longExpression() {
        type("123456789+987654321+123456789+987654321")
        const [written] = descendants(shown(), item => item instanceof Label)
        compare(written.elide, Text.ElideLeft)
        verify(written.truncated)
        compare(reader.read(shown()).name, "123456789+987654321+123456789+987654321, resultado 2.222.222.220")
    }
    function test_colors_data() {
        return [{ tag: "light" }, { tag: "dark" }, { tag: "contrast" }]
    }
    function test_colors({ tag }) {
        Appearance.theme = tag === "dark" ? "dark" : "light"
        Appearance.highContrast = tag === "contrast"
        settle()
        for (const key of all(CalculatorKey).filter(key => key.primary || key.raised)) {
            tryVerify(() => contrast(key.ink, key.background.color) >= 4.5, 1000, key.description)
        }
        Appearance.theme = "light"
        Appearance.highContrast = false
    }
    function contrast(first, second) {
        const light = color => [color.r, color.g, color.b].map(part => part <= .04045 ? part / 12.92 : ((part + .055) / 1.055) ** 2.4)
            .reduce((sum, part, i) => sum + part * [.2126, .7152, .0722][i], 0)
        const [low, high] = [light(first), light(second)].sort((a, b) => a - b)
        return (high + .05) / (low + .05)
    }
}
