import QtQuick
import QtQuick.Templates as T
import QtTest
import Orla
import Orla.App
import Orla.Files
import Orla.NotesApp
import Orla.Settings

// Spec 0029: the window of the notes over a home that is only of this test, beside of the prototype, by keyboard, with
// the pointer, and as an assistive program reads it.
TestCase {
    id: suite

    property var app: null
    property list<string> different: []

    name: "Notes"
    when: windowShown
    width: 200
    height: 200
    visible: true

    Component { id: windowType; Main {} }
    Component { id: padType; TextEdit {} }
    SignalSpy { id: refused; target: FileManager; signalName: "refused" }

    function initTestCase() {
        for (const folder of ["Documentos", "Área de trabalho"]) {
            for (const name of disk.names(folder)) {
                disk.remove(`${folder}/${name}`)
            }
        }
        app = windowType.createObject(null)
        verify(app)
        app.requestActivate()
        tryCompare(app, "active", true)
    }
    function cleanupTestCase() {
        app.destroy()
    }
    function init() {
        // KWindowSystem looks for a compositor of its own.
        failOnWarning(/^(?!Failed to create wl_display|Could not find any platform plugin)/)
        Theme.motionRequested = false
        different = []
        app.width = 780 - 2 * Theme.frameSide
        app.height = 540 - Theme.frameTop - Theme.frameSide
        NotePreferences.size = 16
        NotePreferences.fixedWidth = false
        NotePreferences.wraps = true
        app.requestActivate()
        tryCompare(app, "active", true)
    }
    function cleanup() {
        Appearance.textScale = 100
        while (overlay(DialogBody) !== undefined || overlay(MenuContent) !== undefined) {
            keyClick(Qt.Key_Escape)
            wait(20)
        }
        app.show("")
        for (const folder of ["Documentos", "Área de trabalho"]) {
            for (const name of disk.names(folder)) {
                disk.remove(`${folder}/${name}`)
            }
        }
        side().clearSearch()
        side().notes.look()
        tryVerify(() => side().notes.count === 0 && !FileOperations.busy)
        disk.clearClipboard()
        all(AppMessage).forEach(card => card.visible = false)
        mouseMove(app.contentItem, 1, 1)
        settle()
        compare(kept(), [])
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
    function one(type) {
        const found = all(type)
        compare(found.length, 1, `only one ${type}`)
        return found[0]
    }
    function overlay(type) {
        const found = descendants(app.contentItem.T.Overlay.overlay, item => item instanceof type)
        return found[found.length - 1]
    }
    function side() {
        return one(NotesSide)
    }
    function area() {
        return one(TextArea)
    }
    function field() {
        return area().field
    }
    function written() {
        return field().text
    }
    function named(name, place = app.contentItem) {
        const [found] = descendants(place, child => reader.read(child).name === name && !child.Accessible.ignored)
        verify(found, `there is no "${name}"`)
        return found
    }
    function texts(place = app.contentItem) {
        return descendants(place, item => item instanceof Label && item.text !== "").map(item => item.text)
    }
    function notes() {
        return all(NoteItem).sort((a, b) => a.y - b.y)
    }
    function titles() {
        return notes().map(item => item.title)
    }
    function current() {
        return notes().find(item => item.checked)?.title ?? ""
    }
    function menuItems() {
        const menu = overlay(MenuContent)
        verify(menu, "no menu")
        return descendants(menu, item => item instanceof MenuItemButton)
    }
    function pick(text) {
        const found = menuItems().find(item => item.text === text)
        verify(found, `no "${text}" in ${menuItems().map(item => item.text)}`)
        mouseClick(found)
        tryVerify(() => overlay(MenuContent) === undefined)
    }
    function message() {
        const [card] = all(AppMessage)
        return card ? descendants(card, item => item instanceof Label)[0].text : ""
    }
    function trouble() {
        const [strip] = all(TroubleStrip)
        return strip ? { text: strip.text, actions: strip.actions.map(action => action.label) } : null
    }
    // What waits apart from the files.
    function kept() {
        return disk.names("../state/orla/notes")
    }
    function settle() {
        waitForPolish(app)
        wait(0)
        waitForPolish(app)
    }

    // --- What a person does ---

    // The documents, from the newest to the oldest. The first one is open.
    function begin(files) {
        files.forEach(([name, text], index) => {
            disk.write(name, text)
            disk.age(name, index + 1)
        })
        side().notes.look()
        tryVerify(() => side().notes.count === files.length)
        show(files[0][0])
    }
    function show(name) {
        app.show(disk.url(name))
        tryVerify(() => app.isOpen)
        settle()
    }
    function type(text) {
        disk.type(text)
    }
    function press(name) {
        settle()
        mouseClick(named(name))
        settle()
    }
    function saved(name, text) {
        tryVerify(() => disk.read(name) === text, 3000, `"${text}" is not in ${name}: ${disk.read(name)}`)
        tryVerify(() => one(NoteBar).status === "Salvo")
    }

    // --- The design ---

    // From the corner of the window, as the prototype was measured.
    function place(item) {
        const at = item.mapToItem(app.contentItem, 0, 0)
        return [at.x + Theme.frameSide, at.y + Theme.frameTop, item.width * item.scale, item.height * item.scale]
    }
    function check(found, wanted, what, parts = [0, 1, 2, 3]) {
        if (!wanted || parts.some(part => Math.abs(found[part] - wanted[part]) > 1)) {
            different.push(`${what}: ${found.map(one => one.toFixed(2))} and not ${wanted}`)
        }
    }
    // Of a text, only where it is drawn, and its middle.
    function checkText(container, wanted) {
        const [text, area] = wanted
        const [label] = descendants(container, item => item instanceof Label && item.text === text)
        verify(label, `no text "${text}" among ${texts(container)}`)
        const at = place(label)
        const free = label.horizontalAlignment === Text.AlignHCenter ? (label.width - label.drawnWidth) / 2 : 0
        // One that does not fit is cut here, and hidden there.
        const width = Math.min(area[2], label.width)
        check([at[0] + free, at[1] + at[3] / 2, label.elide === Text.ElideNone ? label.drawnWidth : width],
            [area[0], area[1] + area[3] / 2, width], text, [0, 1, 2])
    }

    // R1.
    function test_measures_data() {
        return ["text", "find", "narrow", "none"].map(tag => ({ tag: tag }))
    }
    function test_measures({ tag }) {
        const wanted = prototype[tag]
        const [, , width, height] = wanted.window
        app.width = width - 2 * Theme.frameSide
        app.height = height - Theme.frameTop - Theme.frameSide
        if (wanted.contents.length > 0) {
            begin(wanted.contents.map(([name, text], index) => [(index < 1 ? "Área de trabalho/" : "Documentos/") + name, text]))
            tryCompare(notes(), "length", wanted.files.length)
        }
        if (tag === "find") {
            press("Localizar no texto")
            type("de")
        }
        settle()

        check(place(one(ContentSheet)), wanted.sheet, "sheet")
        check(place(named("Novo documento", side())), wanted.add, "new")
        compare(all(SearchField).length, wanted.search ? 1 : 0)
        if (wanted.search) {
            check(place(one(SearchField)), wanted.search, "search")
        }
        notes().forEach((item, index) => {
            const file = wanted.files[index]
            check(place(item), file.place, item.title)
            check(place(descendants(item, one => one instanceof AppIcon)[0]), file.picture, `picture of ${item.title}`)
            for (const line of file.lines.filter(Boolean)) {
                checkText(item, line)
            }
        })
        if (wanted.name) {
            const bar = one(NoteBar)
            const [writer] = descendants(bar, item => item instanceof TextLine)
            compare(writer.text, wanted.name[0])
            // The room inside of the field.
            const [left, , room] = wanted.name[1]
            check([place(writer)[0], 0, place(writer)[2]], [left + Theme.noteNamePadding, 0, room - 2 * Theme.noteNamePadding], "name", [0, 2])
            const tools = descendants(bar, item => item instanceof IconButton)
            compare(tools.length, wanted.tools.length)
            tools.forEach((tool, index) => check(place(tool), wanted.tools[index], tool.text))
            check(place(area()), wanted.area, "area")
            check([field().x + area().x, field().y], [wanted.padding[1], wanted.padding[0]], "beginning of the text", [0])
            // The text takes as many lines, and each one is as high.
            check([area().contentHeight], [wanted.scroll], "height of the text", [0])
            const foot = one(NoteFoot)
            check(place(foot), wanted.foot, "foot")
            wanted.counts.forEach(line => checkText(foot, line))
        }
        if (wanted.strip) {
            const strip = one(FindStrip)
            check(place(strip), wanted.strip, "strip")
            const fields = descendants(strip, item => item instanceof TextField)
            compare(fields.length, wanted.fields.length)
            fields.forEach((item, index) => check(place(item), wanted.fields[index], item.placeholder))
            checkText(strip, wanted.hits)
            wanted.buttons.forEach(([name, area]) => check(place(named(name, strip)), area, name))
        }
        for (const [title, button] of wanted.empty) {
            checkText(one(ContentSheet), title)
            check(place(named("Novo documento", one(ContentSheet))), button, "new, in the middle")
        }
        compare(different.join("\n"), "")
    }

    // R11.
    function test_isRead() {
        begin([["Documentos/Ideias.txt", "Ideias soltas\n\nUm papel"], ["Documentos/Vazia.md", ""]])
        app.width = 1000
        settle()
        const lines = descendants(app.contentItem, child => {
            const read = reader.read(child)
            return read.name && !read.invisible && read.role !== "Client" && !child.Accessible.ignored
        }).map(child => reader.read(child)).map(read => `${read.role}: ${read.name}`)
        compare(lines, ["EditableText: Procurar documentos", "Button: Novo documento", "List: Documentos",
            "ListItem: Ideias", "ListItem: Vazia.md",
            "StaticText: Salvo", "CheckBox: Localizar no texto", "Button: Diminuir letra", "Button: Aumentar letra", "Button: Mais opções",
            "EditableText: Nome do documento", "EditableText: Texto do documento",
            "StaticText: 4 palavras, 23 caracteres", "StaticText: Lin 1, col 1", "StaticText: ~/Documentos"])
        compare(notes().map(item => reader.read(item)).map(read => [read.description, read.selected]), [["Um papel", true], ["Vazio", false]])
        compare(reader.read(field()).content.replace(/\u2029/g, "\n"), "Ideias soltas\n\nUm papel")
        compare(app.title, "Ideias.txt")
    }

    // --- Writing ---

    // R2.
    function test_writes() {
        begin([["Documentos/a.txt", "um"], ["Documentos/b.txt", "outro"]])
        verify(field().activeFocus)
        compare(field().cursorPosition, 0)
        app.width = 1000
        settle()
        keyClick(Qt.Key_End, Qt.ControlModifier)
        type(" maré")
        compare(one(NoteBar).status, "Salvando…")
        compare(disk.read("Documentos/a.txt"), "um")
        saved("Documentos/a.txt", "um maré")
        verify(texts(one(NoteFoot)).includes("2 palavras, 7 caracteres"))
        verify(texts(one(NoteFoot)).includes("Lin 1, col 8"))
        // Four spaces, as the prototype, and then the text can be left with Shift.
        keyClick(Qt.Key_Tab)
        keyClick(Qt.Key_Return)
        saved("Documentos/a.txt", "um maré    \n")
        verify(texts(one(NoteFoot)).includes("Lin 2, col 1"))
        // A line as all the others, and not one that only the editor knows.
        keyClick(Qt.Key_Return, Qt.ShiftModifier)
        saved("Documentos/a.txt", "um maré    \n\n")
        keyClick(Qt.Key_Backspace)
        type("x")
        keyClick(Qt.Key_S, Qt.ControlModifier)
        compare(disk.read("Documentos/a.txt"), "um maré    \nx")
        tryVerify(() => message() === "Documento salvo")
        // What is not written yet goes with the document.
        type("y")
        mouseClick(notes().find(item => item.title === "b"))
        compare(disk.read("Documentos/a.txt"), "um maré    \nxy")
        tryVerify(() => written() === "outro")
        compare(current(), "b")
        verify(field().activeFocus)
        // And what was written there cannot come back here.
        keyClick(Qt.Key_Z, Qt.ControlModifier)
        compare(written(), "outro")
    }
    // Every line has the place that it would have in a text that was just opened, and undoing is one step.
    function test_paste_data() {
        return [
            { tag: "at the beginning", from: 0, to: 0, text: "Mar" },
            { tag: "several lines", from: 0, to: 0, text: "Mar\ncéu\n\nareia\n" },
            { tag: "in the middle", from: 7, to: 7, text: "x\ny\nz" },
            { tag: "over all of it", from: 0, to: 17, text: "Mar\ncéu" }
        ]
    }
    function test_paste({ from, to, text }) {
        const before = "Um\nDois\nTrês\nMeia"
        disk.write("Documentos/a.txt", before)
        verify(app.show(disk.url("Documentos/a.txt")))
        tryCompare(field(), "text", before)
        const pad = createTemporaryObject(padType, suite, { text: text })
        pad.selectAll()
        pad.copy()
        field().select(from, to)
        field().forceActiveFocus()
        keyClick(Qt.Key_V, Qt.ControlModifier)
        const after = before.slice(0, from) + text + before.slice(to)
        compare(written(), after)
        const line = Theme.noteTextLeading * 16
        const places = () => after.split("\n").reduce((starts, one) => starts.concat(starts[starts.length - 1] + one.length + 1), [0])
            .slice(0, -1).map(start => field().mapToItem(area(), field().positionToRectangle(start)).y)
        tryVerify(() => places().every((y, i, all) => i === 0 || Math.abs(y - all[i - 1] - line) < .5), 1000, `${places()}`)
        keyClick(Qt.Key_Z, Qt.ControlModifier)
        compare(written(), before)
        keyClick(Qt.Key_Z, Qt.ControlModifier | Qt.ShiftModifier)
        compare(written(), after)
        tryVerify(() => places().every((y, i, all) => i === 0 || Math.abs(y - all[i - 1] - line) < .5), 1000, `${places()}`)
    }
    function test_empties() {
        begin([["Documentos/a.txt", ""]])
        verify(texts(area()).includes("Comece a escrever…"))
        type("a")
        verify(!texts(area()).includes("Comece a escrever…"))
        saved("Documentos/a.txt", "a")
        tryVerify(() => notes()[0].detail === "a")
        keyClick(Qt.Key_Backspace)
        saved("Documentos/a.txt", "")
        tryVerify(() => notes()[0].detail === "Vazio")
    }

    // R7.
    function test_new() {
        compare(titles(), [])
        verify(texts().includes("Nenhum documento aberto"))
        verify(texts().includes("Nenhum documento"))
        mouseClick(named("Novo documento", one(ContentSheet)))
        tryVerify(() => app.isOpen)
        settle()
        compare(disk.names("Documentos"), ["Sem título.txt"])
        compare(app.title, "Sem título.txt")
        verify(field().activeFocus)
        type("oi")
        // While something is looked for, it would not be seen.
        side().notes.wanted = "nada"
        keyClick(Qt.Key_N, Qt.ControlModifier)
        tryVerify(() => app.title === "Sem título 2.txt")
        compare(disk.read("Documentos/Sem título.txt"), "oi")
        compare(side().notes.wanted, "")
        tryVerify(() => current() === "Sem título 2")
    }
    function test_rename() {
        begin([["Documentos/a.txt", "um"], ["Documentos/b.txt", "dois"]])
        const bar = one(NoteBar)
        const [writer] = descendants(bar, item => item instanceof TextLine)
        const rename = name => {
            mouseClick(writer)
            keyClick(Qt.Key_A, Qt.ControlModifier)
            type(name)
            keyClick(Qt.Key_Return)
        }
        type("a")
        rename("Maré alta")
        // Without what tells the type, that stays.
        tryVerify(() => app.title === "Maré alta.txt")
        compare(disk.names("Documentos"), ["b.txt", "Maré alta.txt"])
        verify(field().activeFocus)
        compare(writer.text, "Maré alta.txt")
        tryVerify(() => titles().join() === "Maré alta,b")
        type("b")
        saved("Documentos/Maré alta.txt", "abum")
        rename("Maré.md")
        tryVerify(() => app.title === "Maré.md")
        // That one is of another document, which keeps it.
        rename("b.txt")
        tryVerify(() => app.title === "b 2.txt")
        tryCompare(writer, "text", "b 2.txt")
        compare(disk.read("Documentos/b.txt"), "dois")
        compare(disk.read("Documentos/b 2.txt"), "abum")
        rename("Maré.md")
        tryVerify(() => app.title === "Maré.md")
        // A point is not always a type.
        rename("Ata 27.12")
        tryVerify(() => app.title === "Ata 27.12.md")
        rename("Maré.md")
        tryVerify(() => app.title === "Maré.md")
        // A folder that is closed.
        disk.lock("Documentos", true)
        rename("x")
        tryVerify(() => message() !== "")
        tryCompare(writer, "text", "Maré.md")
        disk.lock("Documentos", false)
        // Given up, or nothing.
        mouseClick(writer)
        type("zz")
        keyClick(Qt.Key_Escape)
        compare(writer.text, "Maré.md")
        verify(field().activeFocus)
        rename("  ")
        compare(writer.text, "Maré.md")
        wait(100)
        compare(disk.names("Documentos"), ["b.txt", "Maré.md"])
        // By leaving it.
        mouseClick(writer)
        keyClick(Qt.Key_A, Qt.ControlModifier)
        type("c")
        mouseClick(area(), 100, 100)
        tryVerify(() => app.title === "c.md")
        // While its menu is there, it is not left.
        mouseClick(writer)
        keyClick(Qt.Key_A, Qt.ControlModifier)
        type("d")
        mouseClick(writer, 20, 20, Qt.RightButton)
        pick("Selecionar tudo")
        compare(app.title, "c.md")
        compare(writer.selectedText, "d")
        keyClick(Qt.Key_Escape)
    }
    function test_menu() {
        begin([["Documentos/a.txt", "um"], ["Documentos/b.txt", "dois"], ["Documentos/c.txt", "três"]])
        type("a")
        press("Mais opções")
        compare(menuItems().map(item => item.text), ["Letra de largura fixa", "Quebrar linhas", "Duplicar", "Mostrar na pasta",
            "Propriedades", "Mover para a lixeira"])
        pick("Duplicar")
        tryVerify(() => app.title === "a 2.txt")
        compare(disk.read("Documentos/a 2.txt"), "aum")
        compare(disk.read("Documentos/a.txt"), "aum")
        // There is no program for it in this test.
        press("Mais opções")
        refused.clear()
        pick("Mostrar na pasta")
        tryCompare(refused, "count", 1)
        tryVerify(() => message() === "Nada aqui mostra pastas")
        // It goes, and the newest one of the others comes.
        tryVerify(() => titles().join() === "a 2,a,b,c")
        press("Mais opções")
        pick("Mover para a lixeira")
        tryVerify(() => app.title === "a.txt")
        verify(!disk.has("Documentos/a 2.txt"))
        verify(disk.has("../data/Trash/files/a 2.txt"))
        compare(trouble(), null)
        // The title comes first, the text a little later.
        tryVerify(() => field().activeFocus)

        // Of another one, that is not open.
        tryVerify(() => titles().join() === "a,b,c")
        mouseClick(notes()[2], 40, 20, Qt.RightButton)
        compare(menuItems().map(item => item.text), ["Abrir em nova janela", "Mostrar na pasta", "Duplicar", "Mover para a lixeira"])
        pick("Duplicar")
        tryVerify(() => disk.has("Documentos/c 2.txt"))
        compare(app.title, "a.txt")
        tryVerify(() => titles().join() === "a,b,c 2,c")
        mouseClick(notes()[1], 40, 20, Qt.RightButton)
        pick("Mover para a lixeira")
        tryVerify(() => titles().join() === "a,c 2,c")
        compare(app.title, "a.txt")
    }

    // R6.
    function test_list() {
        begin([["Documentos/Maré.txt", "alta"], ["Documentos/Viagem/Lista.md", "# Lista\nprotetor solar"], ["Área de trabalho/Nota.txt", "maresia"]])
        compare(titles(), ["Maré", "Lista.md", "Nota"])
        compare(notes().map(item => item.detail), ["alta", "protetor solar", "maresia"])
        // By keyboard: one stop, the arrows, and Enter.
        const search = one(SearchField)
        mouseClick(search)
        type("mare")
        tryVerify(() => titles().join() === "Maré,Nota")
        keyClick(Qt.Key_Down)
        compare(reader.read(app.activeFocusItem).name, "Maré")
        verify(app.activeFocusItem.visualFocus)
        keyClick(Qt.Key_Down)
        keyClick(Qt.Key_Down)
        compare(reader.read(app.activeFocusItem).name, "Nota")
        keyClick(Qt.Key_Return)
        tryVerify(() => app.title === "Nota.txt")
        tryVerify(() => field().activeFocus)
        mouseClick(search)
        type("xyz")
        tryVerify(() => texts(side()).includes("Nenhum documento"))
        keyClick(Qt.Key_A, Qt.ControlModifier)
        keyClick(Qt.Key_Delete)
        tryVerify(() => titles().length === 3)
        // What others do.
        disk.write("Documentos/Nova.txt", "x")
        tryVerify(() => titles()[0] === "Nova")
        disk.remove("Documentos/Nova.txt")
        tryVerify(() => titles().join() === "Maré,Lista.md,Nota")
        // The menu, without the pointer.
        notes()[0].forceActiveFocus(Qt.TabFocusReason)
        keyClick(Qt.Key_Menu)
        compare(menuItems()[0].activeFocus, true)
        keyClick(Qt.Key_Escape)
        tryVerify(() => notes()[0].visualFocus)
    }
    function test_manyNotes() {
        begin(Array.from({ length: 40 }, (one, index) => [`Documentos/Nota ${index + 1}.txt`, "x"]))
        verify(notes().length < 20)
        notes()[0].forceActiveFocus(Qt.TabFocusReason)
        for (let i = 0; i < 39; ++i) {
            keyClick(Qt.Key_Down)
        }
        compare(reader.read(app.activeFocusItem).name, "Nota 40")
        const at = app.activeFocusItem.mapToItem(app.contentItem, 0, 0)
        verify(at.y > 0 && at.y + app.activeFocusItem.height <= app.height)
    }

    // R8.
    function test_find() {
        begin([["Documentos/a.txt", "Maré alta\nmare baixa\nMARÉ morta"]])
        keyClick(Qt.Key_F, Qt.ControlModifier)
        const strip = one(FindStrip)
        const [words, others] = descendants(strip, item => item instanceof TextField)
        verify(words.activeFocus)
        verify(!named("Próximo").enabled)
        type("maré")
        tryVerify(() => texts(strip).includes("3 vezes"))
        const selected = () => [field().selectionStart, field().selectedText]
        keyClick(Qt.Key_Return)
        compare(selected(), [0, "Maré"])
        keyClick(Qt.Key_Return)
        compare(selected(), [10, "mare"])
        verify(words.activeFocus)
        keyClick(Qt.Key_Return, Qt.ShiftModifier)
        compare(selected(), [0, "Maré"])
        keyClick(Qt.Key_Return, Qt.ShiftModifier)
        compare(selected(), [21, "MARÉ"])
        press("Próximo")
        compare(selected(), [0, "Maré"])
        keyClick(Qt.Key_A, Qt.ControlModifier)
        mouseClick(others)
        type("onda")
        press("Trocar todos")
        compare(written(), "onda alta\nonda baixa\nonda morta")
        tryVerify(() => message() === "3 trocas feitas")
        verify(!named("Trocar todos").enabled)
        keyClick(Qt.Key_Escape)
        compare(all(FindStrip).length, 0)
        verify(field().activeFocus)
        // All of them at once.
        keyClick(Qt.Key_Z, Qt.ControlModifier)
        compare(written(), "Maré alta\nmare baixa\nMARÉ morta")
        saved("Documentos/a.txt", "Maré alta\nmare baixa\nMARÉ morta")
        // It begins with what is selected.
        field().select(5, 9)
        press("Localizar no texto")
        verify(named("Localizar no texto").checked)
        const [again] = descendants(one(FindStrip), item => item instanceof TextField)
        compare(again.text, "alta")
        tryVerify(() => texts(one(FindStrip)).includes("1 vez"))
        press("Localizar no texto")
        verify(!named("Localizar no texto").checked)
        compare(all(FindStrip).length, 0)
        verify(field().activeFocus)
    }
    function test_findFarAway() {
        begin([["Documentos/a.txt", "linha\n".repeat(300) + "alvo\n" + "linha\n".repeat(300)]])
        keyClick(Qt.Key_F, Qt.ControlModifier)
        type("alvo")
        tryVerify(() => texts(one(FindStrip)).includes("1 vez"))
        keyClick(Qt.Key_Return)
        const at = () => field().positionToRectangle(field().selectionStart).y * field().scale + field().y - area().contentY
        verify(at() > .3 * area().height && at() < .7 * area().height, at())
        keyClick(Qt.Key_Escape)
        keyClick(Qt.Key_Home, Qt.ControlModifier)
        compare(area().contentY, 0)
        keyClick(Qt.Key_End, Qt.ControlModifier)
        verify(Math.abs(area().contentY + area().height - area().contentHeight) < 1)
        keyClick(Qt.Key_PageUp)
        keyClick(Qt.Key_PageUp)
        verify(area().contentY + area().height < area().contentHeight - area().height / 2)
        keyClick(Qt.Key_PageDown, Qt.ShiftModifier)
        verify(field().selectedText.length > 20)
    }

    // --- What may go wrong ---

    // R4.
    function test_conflict_data() {
        return [{ tag: "mine", choose: "Manter o meu", text: "meu um" }, { tag: "theirs", choose: "Usar o outro", text: "deles" }]
    }
    function test_conflict({ choose, text }) {
        begin([["Documentos/a.txt", "um"]])
        type("meu ")
        disk.write("Documentos/a.txt", "deles")
        tryVerify(() => trouble() !== null)
        compare(trouble(), { text: "Outro programa mudou este documento enquanto você escrevia.", actions: ["Manter o meu", "Usar o outro"] })
        compare(one(NoteBar).status, "Não salvo")
        compare(written(), "meu um")
        press(choose)
        tryVerify(() => trouble() === null)
        tryVerify(() => written() === text)
        saved("Documentos/a.txt", text)
    }
    function test_otherProgram() {
        begin([["Documentos/a.txt", "linha\n".repeat(200)]])
        field().cursorPosition = 600
        settle()
        const [before, cursor] = [area().contentY, field().cursorPosition]
        verify(before > 0)
        disk.write("Documentos/a.txt", "linha\n".repeat(200) + "mais")
        tryVerify(() => written().endsWith("mais"))
        settle()
        // The person is where they were.
        compare([area().contentY, field().cursorPosition], [before, cursor])
        compare(trouble(), null)
    }
    function test_gone() {
        begin([["Documentos/a.txt", "um"], ["Documentos/b.txt", "dois"]])
        disk.remove("Documentos/a.txt")
        tryVerify(() => trouble() !== null)
        compare(trouble().actions, ["Salvar de novo", "Fechar"])
        press("Salvar de novo")
        compare(disk.read("Documentos/a.txt"), "um")
        compare(trouble(), null)
        disk.remove("Documentos/a.txt")
        tryVerify(() => trouble() !== null)
        type("x")
        press("Fechar")
        tryVerify(() => app.title === "b.txt")
        tryVerify(() => written() === "dois")
        verify(!disk.has("Documentos/a.txt"))
        compare(kept(), [])
    }
    // R3.
    function test_unsaved() {
        disk.makeFolder("Documentos/Fechada")
        begin([["Documentos/Fechada/a.txt", "um"], ["Documentos/b.txt", "dois"]])
        disk.lock("Documentos/Fechada/a.txt", true)
        disk.lock("Documentos/Fechada", true)
        type("x")
        tryVerify(() => trouble() !== null, 3000)
        compare(trouble(), {
            text: "Não foi possível salvar. Você não tem permissão para este arquivo. O que você escreveu está guardado à parte.",
            actions: ["Tentar de novo", "Salvar em Documentos"]
        })
        compare(kept().length, 1)
        // Its name cannot be changed before that, nor can it go away.
        press("Mais opções")
        pick("Mover para a lixeira")
        tryVerify(() => message() === "Primeiro salve este documento")
        verify(disk.has("Documentos/Fechada/a.txt"))
        // Another one, and back.
        mouseClick(notes().find(item => item.title === "b"))
        tryVerify(() => written() === "dois")
        compare(trouble(), null)
        disk.lock("Documentos/Fechada", false)
        disk.lock("Documentos/Fechada/a.txt", false)
        mouseClick(notes().find(item => item.title === "a"))
        tryVerify(() => trouble() !== null)
        verify(trouble().text.startsWith("Há um texto deste documento que não chegou a ser salvo. Hoje"), trouble().text)
        compare(written(), "um")
        press("Recuperar")
        compare(written(), "xum")
        saved("Documentos/Fechada/a.txt", "xum")
        compare(trouble(), null)
        compare(kept(), [])
    }
    function test_savesInTheDocuments() {
        disk.makeFolder("Documentos/Fechada")
        begin([["Documentos/Fechada/a.txt", "um"]])
        disk.lock("Documentos/Fechada/a.txt", true)
        disk.lock("Documentos/Fechada", true)
        type("x")
        tryVerify(() => trouble() !== null, 3000)
        press("Salvar em Documentos")
        compare(disk.read("Documentos/a.txt"), "xum")
        compare(trouble(), null)
        tryVerify(() => texts(one(NoteFoot)).includes("~/Documentos"))
        disk.lock("Documentos/Fechada", false)
    }
    // R5.
    function test_refuses() {
        begin([["Documentos/a.txt", "um"], ["Documentos/foto.txt", "\u0000\u0001"]])
        mouseClick(notes()[1])
        tryVerify(() => texts().includes("“foto.txt” não abre aqui"))
        settle()
        verify(texts().includes("O que há neste arquivo não é um texto."))
        compare(all(TextArea).length, 0)
        // The keyboard is where there is something to do.
        compare(reader.read(app.activeFocusItem).name, "foto")
        keyClick(Qt.Key_F, Qt.ControlModifier)
        compare(all(FindStrip).length, 0)
        keyClick(Qt.Key_Up)
        keyClick(Qt.Key_Return)
        tryVerify(() => app.title === "a.txt" && written() === "um")
    }
    function test_onlyToRead() {
        disk.write("Documentos/a.txt", "um")
        disk.lock("Documentos/a.txt", true)
        show("Documentos/a.txt")
        compare(trouble(), { text: "Você pode ler este arquivo, mas não mudar.", actions: [] })
        type("x")
        compare(written(), "um")
        keyClick(Qt.Key_F, Qt.ControlModifier)
        const strip = one(FindStrip)
        compare(descendants(strip, item => item instanceof TextField).length, 1)
        compare(descendants(strip, item => item instanceof Button).map(item => item.text), ["Próximo"])
        keyClick(Qt.Key_Escape)
        // The Tab key only moves here.
        keyClick(Qt.Key_Tab)
        verify(!field().activeFocus)
        disk.lock("Documentos/a.txt", false)
    }
    function test_olderLetters() {
        disk.writeOld("Documentos/a.txt", "Maré")
        show("Documentos/a.txt")
        compare(written(), "Maré")
        compare(trouble().actions, ["Permitir mudanças"])
        press("Permitir mudanças")
        compare(trouble(), null)
        verify(field().activeFocus)
        keyClick(Qt.Key_End)
        type("s")
        saved("Documentos/a.txt", "Marés")
    }
    function test_closing() {
        begin([["Documentos/a.txt", "um"]])
        type("x")
        const other = windowType.createObject(null)
        other.show(disk.url("Documentos/a.txt"))
        other.close()
        // It kept what it had, here nothing.
        app.requestActivate()
        tryCompare(app, "active", true)
        saved("Documentos/a.txt", "xum")
        // The next beginning of the program takes what was left with no file.
        compare(OpenNotes.windows.length, 1)
        compare(OpenNotes.windowOf(disk.url("Documentos/a.txt")), app)
        compare(OpenNotes.windowOf(disk.url("Documentos/b.txt")), null)
    }

    // --- How it looks ---

    // R10.
    function test_preferences() {
        begin([["Documentos/a.txt", "palavra ".repeat(400) + "\n    x"]])
        const height = area().contentHeight
        press("Aumentar letra")
        keyClick(Qt.Key_Plus, Qt.ControlModifier)
        compare(NotePreferences.size, 18)
        tryVerify(() => area().contentHeight > height)
        keyClick(Qt.Key_Minus, Qt.ControlModifier)
        press("Diminuir letra")
        compare(NotePreferences.size, 16)
        press("Mais opções")
        compare(menuItems().filter(item => item.checked).map(item => item.text), ["Quebrar linhas"])
        pick("Quebrar linhas")
        tryVerify(() => area().contentWidth > 2 * area().width)
        verify(area().contentHeight < height)
        mouseClick(area(), 200, 30)
        keyClick(Qt.Key_End)
        verify(area().contentX > area().width)
        keyClick(Qt.Key_Home)
        compare(area().contentX, 0)
        press("Mais opções")
        pick("Letra de largura fixa")
        compare(field().font.family, Theme.monoFontFamily)
        press("Mais opções")
        compare(menuItems().filter(item => item.checked).map(item => item.text), ["Letra de largura fixa"])
    }

    // R11.
    function test_sizes_data() {
        const sizes = []
        for (const [width, height] of [[380, 300], [500, 420], [700, 500], [780, 540], [1400, 900]]) {
            for (const scale of [85, 100, 135]) {
                sizes.push({ tag: `${width}x${height} ${scale}%`, width: width, height: height, scale: scale })
            }
        }
        return sizes
    }
    function test_sizes({ width, height, scale }) {
        Appearance.textScale = scale
        app.width = width - 2 * Theme.frameSide
        app.height = height - Theme.frameTop - Theme.frameSide
        begin([["Documentos/Um nome comprido de documento, com várias palavras.txt", "um ".repeat(400)], ["Documentos/b.txt", "dois"]])
        disk.write("Documentos/Um nome comprido de documento, com várias palavras.txt", "outro")
        press("Localizar no texto")
        type("dois")
        settle()
        const page = app.contentItem
        const inside = (item, what) => {
            const at = item.mapToItem(page, 0, 0)
            verify(at.x >= -.5 && at.x + item.width * item.scale <= page.width + .5, `${what} leaves the window`)
            verify(at.y >= -.5 && at.y + item.height * item.scale <= page.height + .5, `${what} leaves the window`)
        }
        for (const item of [...all(IconButton), ...all(Button), ...all(TextField), one(NoteFoot), area()]) {
            inside(item, reader.read(item).name || item)
        }
        for (const item of [...all(TextField), area()]) {
            verify(item.width >= 60, `${item} has only ${item.width}`)
        }
        for (const note of notes()) {
            for (const label of descendants(note, item => item instanceof Label)) {
                const at = label.mapToItem(note, 0, 0)
                verify(at.y >= 0 && at.y + label.height <= note.height + 1, `"${label.text}" leaves its item`)
            }
        }
        // The words of the foot are never one over the other.
        const foot = descendants(one(NoteFoot), item => item instanceof Label).filter(item => item.width > 0)
            .map(item => [item.mapToItem(page, 0, 0).x, item.width]).sort((a, b) => a[0] - b[0])
        for (let i = 1; i < foot.length; ++i) {
            verify(foot[i - 1][0] + foot[i - 1][1] <= foot[i][0], `foot: ${foot}`)
        }
    }
    function test_tab() {
        begin([["Documentos/a.txt", "um"], ["Documentos/b.txt", "dois"]])
        field().forceActiveFocus(Qt.BacktabFocusReason)
        const seen = []
        for (let i = 0; i < 12; ++i) {
            keyClick(Qt.Key_Backtab, Qt.ShiftModifier)
            const name = reader.read(app.activeFocusItem).name
            seen.push(name)
            if (name === "Texto do documento") {
                break
            }
        }
        compare(seen, ["Nome do documento", "Mais opções", "Aumentar letra", "Diminuir letra", "Localizar no texto", "a", "Novo documento",
            "Procurar documentos", "Texto do documento"])
    }
}
