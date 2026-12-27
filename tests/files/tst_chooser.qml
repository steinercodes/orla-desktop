import QtQuick
import QtTest
import Orla
import Orla.App
import Orla.Files
import Orla.FilesApp
import Orla.Settings

// Spec 0027: the window where a person chooses files for another program, by keyboard, with the pointer, and as an
// assistive program reads it. Over the window that asks, with real programs: tests/portals/integration/test_files.py.
TestCase {
    id: suite

    property ChooserWindow app: null
    property var answers: []

    name: "Chooser"
    when: windowShown
    width: 200
    height: 200
    visible: true

    Component { id: windowType; ChooserWindow {} }
    Component { id: choiceType; FileChoice {} }

    function init() {
        // KWindowSystem looks for its compositor, which is not here.
        failOnWarning(/^(?!Failed to create wl_display|Could not find any platform plugin)/)
        Theme.motionRequested = false
        FilePreferences.view = "grid"
        FilePreferences.sorting = "name"
        FilePreferences.hidden = false
        FilePreferences.oneClick = false
    }
    function cleanup() {
        Appearance.textScale = 100
        app?.choice.cancel()
        tryCompare(suite, "app", null)
        for (const name of ["Documentos/novo.txt", "Documentos/Pasta nova", "Documentos/Nova pasta"]) {
            disk.remove(name)
        }
        tryVerify(() => !FileOperations.busy)
    }

    // Returns once its folder is here.
    function ask(request, readingTime = 0) {
        answers = []
        const choice = choiceType.createObject(null)
        choice.request = request
        choice.chosen.connect(files => answers = files.map(one => decodeURIComponent(one.toString().slice(disk.url("").toString().length + 1))))
        choice.canceled.connect(() => answers = null)
        app = windowType.createObject(null, { choice: choice, readingTime: readingTime })
        verify(app)
        app.Component.destruction.connect(() => app = null)
        app.requestActivate()
        tryCompare(app, "active", true)
        settle()
        return choice
    }
    function settle() {
        tryVerify(() => !app.files.loading)
        waitForPolish(app)
        wait(0)
        waitForPolish(app)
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
    function all(type) {
        return descendants(app.contentItem, item => item instanceof type)
    }
    function names() {
        return all(FileItem).sort((a, b) => a.row - b.row).map(item => item.entry.name)
    }
    function item(name) {
        const found = all(FileItem).find(one => one.entry.name === name)
        verify(found, `there is no "${name}" among ${names()}`)
        return found
    }
    function button(text) {
        const found = descendants(app.contentItem, item => item.text === text && item.clicked !== undefined)
        verify(found.length > 0, `there is no "${text}"`)
        return found[found.length - 1]
    }
    function has(text) {
        return descendants(app.contentItem, item => item instanceof Label && item.text === text).length > 0
    }
    function choose(name) {
        mouseClick(item(name))
        compare(app.selection.map(entry => entry.name), [name])
    }
    function field() {
        return all(ChoiceBar)[0].children[1].children[0].children[1]
    }
    function overlay(type) {
        return descendants(app.contentItem.Overlay?.overlay ?? app.contentItem.parent ?? app.contentItem, item => item instanceof type)[0]
    }

    // R2: one file, and only of those that the program takes.
    // An empty folder is empty, unless something in it was left out.
    function test_emptyFolder_data() {
        return [{ tag: "every file", filter: { name: "Todos", patterns: ["*"] }, title: "Esta pasta está vazia" },
            { tag: "only some", filter: { name: "Fotos", types: ["image/*"] }, title: "Nada deste tipo aqui" }]
    }
    function test_emptyFolder(data) {
        disk.makeFolder("Documentos/Vazia")
        ask({ kind: "file", title: "Abrir", folder: disk.url("Documentos/Vazia"), filters: [data.filter] })
        compare(app.emptyWords.title, data.title)
        disk.remove("Documentos/Vazia")
    }

    function test_oneFile() {
        const choice = ask({ kind: "file", title: "Programa: Abrir", folder: disk.url("Imagens"),
            filters: [{ name: "Fotos de dia", patterns: ["*dia.JPG"] }, { name: "Tudo" }] })
        compare(app.title, "Programa: Abrir")
        compare(names(), ["Corrente de dia.jpg", "Dunas de dia.jpg", "Orla de dia.jpg", "Salinas de dia.jpg", "Serra de dia.jpg"])
        const open = button("Abrir")
        verify(!open.enabled)
        // A letter goes to the first one, and then to the next one.
        for (const letter of ["c", "s", "s"]) {
            disk.type(letter)
            wait(1050)
        }
        compare(app.selection.map(entry => entry.name), ["Serra de dia.jpg"])
        disk.type("c")
        compare(app.selection.map(entry => entry.name), ["Corrente de dia.jpg"])
        // Another filter shows the others, and what was selected stays.
        choose("Dunas de dia.jpg")
        verify(open.enabled)
        const list = button("Fotos de dia")
        compare(list.Accessible.name, "Arquivos que aparecem")
        list.forceActiveFocus(Qt.TabFocusReason)
        keyClick(Qt.Key_Down)
        tryVerify(() => app.options.opened)
        keyClick(Qt.Key_Down)
        keyClick(Qt.Key_Return)
        tryCompare(choice, "filterIndex", 1)
        compare(names().length, 10)
        compare(app.selection.length, 1)
        // Only one, whatever a person tries.
        mouseClick(item("Orla de dia.jpg"), 40, 40, Qt.LeftButton, Qt.ControlModifier)
        compare(app.selection.map(entry => entry.name), ["Orla de dia.jpg"])
        keyClick(Qt.Key_A, Qt.ControlModifier)
        compare(app.selection.length, 1)
        mouseClick(open)
        tryCompare(suite, "app", null)
        compare(answers, ["Imagens/Orla de dia.jpg"])
    }
    function test_severalFiles() {
        ask({ kind: "file", several: true, title: "Abrir", folder: disk.url("Documentos") })
        choose("Atalhos de teclado.txt")
        mouseClick(item("Lista de compras.txt"), 40, 40, Qt.LeftButton, Qt.ControlModifier)
        verify(has("2 selecionados"))
        // All of the files, and none of the folders, which could not be part of the answer.
        keyClick(Qt.Key_A, Qt.ControlModifier)
        compare(app.selection.map(entry => entry.name), names().filter(name => name.includes(".")))
        verify(app.selection.length > 1 && app.selection.length < names().length && button("Abrir").enabled)
        // One of them alone may be opened.
        mouseClick(item("Viagem"), 40, 40, Qt.LeftButton, Qt.ControlModifier)
        verify(!app.selection.some(entry => entry.name === "Viagem"))
        // Into a folder, with Enter, and what was selected does not come along.
        choose("Viagem")
        keyClick(Qt.Key_Return)
        tryVerify(() => Places.same(app.trip.folder, disk.url("Documentos/Viagem")))
        settle()
        compare(app.selection.length, 0)
        compare(answers, [])
        mouseDoubleClickSequence(item("O que levar.txt"))
        tryCompare(suite, "app", null)
        compare(answers, ["Documentos/Viagem/O que levar.txt"])
    }
    // A single click never answers, also for a person who opens with it.
    function test_oneClick() {
        FilePreferences.oneClick = true
        ask({ kind: "file", title: "Abrir", folder: disk.url("Documentos") })
        choose("Lista de compras.txt")
        verify(app !== null)
        mouseClick(item("Viagem"))
        tryVerify(() => Places.same(app.trip.folder, disk.url("Documentos/Viagem")))
        settle()
        mouseDoubleClickSequence(item("O que levar.txt"))
        tryCompare(suite, "app", null)
        compare(answers, ["Documentos/Viagem/O que levar.txt"])
    }
    // Only by keyboard: what was found below, and an address that was written.
    function test_searchAndAddress() {
        ask({ kind: "file", title: "Abrir", folder: disk.url("Documentos"), filters: [{ name: "Textos", types: ["text/plain"] }] })
        keyClick(Qt.Key_F, Qt.ControlModifier)
        disk.type("levar")
        tryVerify(() => !app.files.loading && names().length === 1)
        keyClick(Qt.Key_Down)
        compare(app.selection.map(entry => entry.name), ["O que levar.txt"])
        // What the program does not take is not given to it.
        keyClick(Qt.Key_L, Qt.ControlModifier)
        disk.type("~/Imagens/Orla de dia.jpg")
        keyClick(Qt.Key_Return)
        tryVerify(() => app.message.visible)
        verify(app !== null)
        keyClick(Qt.Key_L, Qt.ControlModifier)
        disk.type("~/Documentos/Viagem/O que levar.txt")
        keyClick(Qt.Key_Return)
        tryCompare(suite, "app", null)
        compare(answers, ["Documentos/Viagem/O que levar.txt"])
    }

    function test_folder() {
        ask({ kind: "folder", title: "Escolher pasta", folder: disk.url("Documentos") })
        compare(names(), ["Viagem"])
        const choose = button("Escolher")
        verify(choose.enabled)
        verify(has("Documentos"))
        keyClick(Qt.Key_Right)
        compare(app.selection.map(entry => entry.name), ["Viagem"])
        verify(has("Viagem"))
        keyClick(Qt.Key_Return)
        tryVerify(() => Places.same(app.trip.folder, disk.url("Documentos/Viagem")))
        settle()
        // Its files are not here, but nobody says that it is empty.
        verify(has("Nenhuma pasta aqui"))
        keyClick(Qt.Key_Return)
        tryCompare(suite, "app", null)
        compare(answers, ["Documentos/Viagem"])
    }

    // What the person was typing in the program says nothing here: not the whole home folder, nor a file.
    function test_strayKeys() {
        ask({ kind: "folder", title: "Pasta", folder: disk.url("Documentos") }, 400)
        for (let i = 0; i < 5; ++i) {
            keyClick(i % 2 ? Qt.Key_V : Qt.Key_Return)
            wait(150)
        }
        verify(app)
        compare(answers, [])
        compare(app.selection.length, 0)
        compare(app.trip.folder, disk.url("Documentos"))
        mouseClick(button("Escolher"))
        verify(app)
        tryCompare(app, "isRead", true)
        keyClick(Qt.Key_Return)
        tryCompare(suite, "app", null)
        compare(answers, ["Documentos"])
    }
    function test_strayEnterWhileSaving() {
        ask({ kind: "save", title: "Salvar", folder: disk.url("Documentos"), name: "novo.txt" }, 400)
        keyClick(Qt.Key_Return)
        wait(50)
        verify(app)
        // A name does not have to wait.
        disk.type("outro")
        compare(app.choice.name, "outro.txt")
        tryCompare(app, "isRead", true)
        keyClick(Qt.Key_Return)
        tryCompare(suite, "app", null)
        compare(answers, ["Documentos/outro.txt"])
    }

    // R3: with a name, never over something else without a yes.
    function test_save() {
        const choice = ask({ kind: "save", title: "Salvar", folder: disk.url("Documentos"), name: "novo.txt", acceptText: "Exportar" })
        const name = field()
        verify(name.activeFocus)
        compare(name.selectedText, "novo")
        const save = button("Exportar")
        disk.type("Lista de compras")
        compare(choice.name, "Lista de compras.txt")
        keyClick(Qt.Key_Return)
        tryVerify(() => app.questions.opened)
        // "Cancel" comes first.
        keyClick(Qt.Key_Return)
        tryVerify(() => !app.questions.opened)
        compare(answers, [])
        name.selectAll()
        keyClick(Qt.Key_Backspace)
        verify(!save.enabled)
        keyClick(Qt.Key_Backspace)
        compare(app.trip.folder, disk.url("Documentos"))
        // A folder with this name is a place to go to.
        disk.type("Viagem")
        keyClick(Qt.Key_Return)
        tryVerify(() => Places.same(app.trip.folder, disk.url("Documentos/Viagem")))
        settle()
        compare(name.text, "novo.txt")
        // The name of one that is there, and then another one.
        choose("O que levar.txt")
        compare(name.text, "O que levar.txt")
        mouseClick(name)
        keyClick(Qt.Key_Home)
        disk.type("Tudo ")
        compare(app.selection.length, 0)
        keyClick(Qt.Key_Return)
        tryCompare(suite, "app", null)
        compare(answers, ["Documentos/Viagem/Tudo O que levar.txt"])
        verify(!disk.has("Documentos/Viagem/Tudo O que levar.txt"))
    }
    function test_replace() {
        ask({ kind: "save", title: "Salvar", folder: disk.url("Documentos"), name: "Lista de compras.txt" })
        mouseClick(button("Salvar"))
        tryVerify(() => app.questions.opened)
        verify(app.questions.text.includes("“Documentos”"))
        app.questions.confirm()
        tryCompare(suite, "app", null)
        compare(answers, ["Documentos/Lista de compras.txt"])
        verify(disk.read("Documentos/Lista de compras.txt").startsWith("Café"))
    }
    // The person sees where the other one is before they decide.
    function test_saveOverOneThatWasFound() {
        ask({ kind: "save", title: "Salvar", folder: disk.url("Documentos"), name: "novo.txt" })
        keyClick(Qt.Key_F, Qt.ControlModifier)
        disk.type("levar")
        tryVerify(() => !app.files.loading && names().length === 1)
        mouseDoubleClickSequence(item("O que levar.txt"))
        tryVerify(() => Places.same(app.trip.folder, disk.url("Documentos/Viagem")))
        settle()
        tryVerify(() => app.selection.length === 1)
        compare(field().text, "O que levar.txt")
        compare(answers, [])
        verify(!app.questions.opened)
    }
    function test_closedFolder() {
        disk.makeFolder("Documentos/Pasta nova")
        disk.close("Documentos/Pasta nova", true)
        ask({ kind: "save", title: "Salvar", folder: disk.url("Documentos/Pasta nova"), name: "novo.txt" })
        verify(has("Você não pode salvar nesta pasta"))
        verify(!button("Salvar").enabled)
        disk.close("Documentos/Pasta nova", false)
    }
    function test_saveSeveral() {
        ask({ kind: "saveIn", title: "Salvar", folder: disk.url("Documentos"), names: ["Lista de compras.txt", "b.txt"] })
        compare(names(), ["Viagem"])
        // The button says what it does.
        choose("Viagem")
        mouseClick(button("Abrir"))
        tryVerify(() => Places.same(app.trip.folder, disk.url("Documentos/Viagem")))
        settle()
        app.trip.up()
        settle()
        app.page.clearSelection()
        mouseClick(button("Salvar"))
        tryCompare(suite, "app", null)
        compare(answers, ["Documentos/Lista de compras 2.txt", "Documentos/b.txt"])
    }

    // R5: what else the program wants to know.
    function test_options() {
        const choice = ask({ kind: "save", title: "Salvar", folder: disk.url("Documentos"), name: "novo.txt",
            options: [{ id: "code", label: "Codificação", values: ["utf8", "latin1"], labels: ["UTF-8", "Latin-1"], value: "utf8" },
                { id: "backup", label: "Guardar uma cópia", value: "false" }] })
        const list = button("UTF-8")
        compare(list.Accessible.name, "Codificação")
        list.forceActiveFocus(Qt.TabFocusReason)
        keyClick(Qt.Key_Return)
        tryVerify(() => app.options.opened)
        keyClick(Qt.Key_Down)
        keyClick(Qt.Key_Return)
        tryCompare(list, "text", "Latin-1")
        keyClick(Qt.Key_Tab)
        const mark = button("Guardar uma cópia")
        verify(mark.activeFocus)
        keyClick(Qt.Key_Space)
        compare(choice.options.map(one => one.value), ["latin1", "true"])
        verify(mark.checked)
    }

    // R6: every way out, and nothing is said about what was seen.
    function test_giveUp_data() {
        return [{ tag: "key" }, { tag: "button" }, { tag: "window" }, { tag: "program" }]
    }
    function test_giveUp(data) {
        const choice = ask({ kind: "file", title: "Abrir", folder: disk.url("Documentos") })
        choose("Lista de compras.txt")
        switch (data.tag) {
        case "key": keyClick(Qt.Key_Escape); break
        case "button": mouseClick(button("Cancelar")); break
        case "window": app.close(); break
        default: choice.cancel()
        }
        tryCompare(suite, "app", null)
        compare(answers, null)
    }

    // Nothing here changes the other files.
    function test_menusAndPlaces() {
        ask({ kind: "file", title: "Abrir", folder: disk.url("Documentos") })
        verify(!all(SideItem).some(one => one.text === "Lixeira"))
        verify(!all(IconButton).some(one => one.text === "Informações"))
        mouseClick(item("Lista de compras.txt"), 40, 40, Qt.RightButton)
        tryVerify(() => app.options.opened)
        compare(app.options.items.filter(one => !one.separator).map(one => one.label), ["Escolher", "Renomear"])
        keyClick(Qt.Key_Escape)
        tryVerify(() => !app.options.opened)
        keyClick(Qt.Key_Delete)
        keyClick(Qt.Key_X, Qt.ControlModifier)
        keyClick(Qt.Key_V, Qt.ControlModifier)
        wait(100)
        compare(names(), ["Viagem", "Atalhos de teclado.txt", "Lista de compras.txt"])
        compare(FileClipboard.files.length, 0)
        // Except to make a folder.
        keyClick(Qt.Key_N, Qt.ControlModifier | Qt.ShiftModifier)
        tryVerify(() => app.page.isRenaming)
        disk.type("Pasta nova")
        keyClick(Qt.Key_Return)
        tryVerify(() => names().includes("Pasta nova"))
    }
    // Without a folder of the program, and one that is not there.
    function test_withoutFolder_data() {
        return [{ tag: "none", folder: "" }, { tag: "gone", folder: "file:///nada/disso" }]
    }
    function test_withoutFolder(data) {
        ask({ kind: "file", title: "Abrir", folder: data.folder })
        verify(Places.same(app.trip.folder, data.tag === "none" ? disk.url("Documentos") : Places.home))
    }

    function test_textFits_data() {
        return [{ tag: "small", scale: 85, width: 680 }, { tag: "large", scale: 135, width: 680 }, { tag: "large and narrow", scale: 135, width: 340 },
            { tag: "narrow", scale: 100, width: 340 }]
    }
    function test_textFits(data) {
        Appearance.textScale = data.scale
        ask({ kind: "save", title: "Salvar", folder: disk.url("Documentos"), name: "novo.txt",
            filters: [{ name: "Documentos de texto com um nome comprido" }, { name: "Tudo" }],
            options: [{ id: "code", label: "Codificação dos caracteres", values: ["utf8"], labels: ["UTF-8"], value: "utf8" }] })
        app.width = data.width
        settle()
        const bar = all(ChoiceBar)[0]
        for (const one of descendants(bar, item => item instanceof Button || item instanceof SelectButton || item instanceof TextField)) {
            const place = one.mapToItem(app.contentItem, 0, 0)
            verify(place.x >= 0 && place.x + one.width <= app.contentItem.width, `${one.text ?? one} is out of the window`)
            verify(place.y + one.height <= app.contentItem.height)
        }
        const [cancel, save] = [button("Cancelar"), button("Salvar")]
        verify(cancel.x + cancel.width <= save.x)
    }
    // Every button, field and list says what it is.
    function test_names() {
        ask({ kind: "save", title: "Salvar", folder: disk.url("Documentos"), name: "novo.txt", filters: [{ name: "Textos" }, { name: "Tudo" }] })
        compare(field().label, "Nome do arquivo")
        const nameless = descendants(app.contentItem, item => item.activeFocusOnTab && item.Accessible.name === "" && !(item instanceof TextInput))
        compare(nameless.map(one => `${one}`), [])
    }
}
