import QtQuick
import QtQuick.Templates as T
import QtTest
import Orla
import Orla.App
import Orla.Files
import Orla.FilesApp
import Orla.Services
import Orla.Settings

// Spec 0025: the window of the files over a home that is only of this test, beside of the prototype, by keyboard, with the
// pointer, and as an assistive program reads it. Dragging needs a compositor: tests/shell/test_files.py.
TestCase {
    id: suite

    property var app: null
    // What is not where the prototype has it.
    property var different: []

    name: "Files"
    when: windowShown
    width: 200
    height: 200
    visible: true

    Component { id: windowType; Main {} }

    function initTestCase() {
        app = windowType.createObject(null)
        verify(app)
        app.requestActivate()
        tryCompare(app, "active", true)
    }
    function cleanupTestCase() {
        app.destroy()
    }
    function init() {
        // KIO says this one of what a person canceled.
        failOnWarning(/^(?!An error occurred during write)/)
        Theme.motionRequested = false
        app.width = 920 - 2 * Theme.frameSide
        app.height = 580 - Theme.frameTop - Theme.frameSide
        FilePreferences.view = "grid"
        FilePreferences.sorting = "name"
        FilePreferences.info = true
        FilePreferences.hidden = false
        FilePreferences.oneClick = false
        FilePreferences.recents = true
    }
    function cleanup() {
        Appearance.textScale = 100
        while (overlay(DialogBody) !== undefined || overlay(MenuContent) !== undefined) {
            keyClick(Qt.Key_Escape)
            wait(20)
        }
        disk.clearClipboard()
        open("")
        disk.remove("Documentos/Provas")
        tryVerify(() => !FileOperations.busy)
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
    function one(type) {
        const found = all(type)
        compare(found.length, 1, `only one ${type}`)
        return found[0]
    }
    function button(text) {
        const found = descendants(app.contentItem, item => item.text === text && item.clicked !== undefined)
        verify(found.length > 0, `there is no "${text}"`)
        return found[0]
    }
    function items() {
        return all(FileItem).sort((a, b) => a.row - b.row)
    }
    function names() {
        return items().map(item => item.entry.name)
    }
    function item(name) {
        const found = items().find(one => one.entry.name === name)
        verify(found, `there is no "${name}" among ${names()}`)
        return found
    }
    function selected() {
        return app.selection.map(entry => entry.name)
    }
    function open(folder) {
        verify(app.visit(folder === "" ? Places.home : folder === "trash" ? Places.trash : disk.url(folder), false))
        settle()
    }
    function settle() {
        tryVerify(() => !app.files.loading)
        waitForPolish(app)
        wait(0)
        waitForPolish(app)
    }
    // From the corner of the window, as the prototype was measured.
    function place(item) {
        const at = item.mapToItem(app.contentItem, 0, 0)
        return [at.x + Theme.frameSide, at.y + Theme.frameTop, item.width, item.height]
    }
    // Of a text, only where it is drawn.
    function words(label) {
        const at = place(label)
        const free = label.width - label.drawnWidth
        const left = label.horizontalAlignment === Text.AlignHCenter ? free / 2 : label.horizontalAlignment === Text.AlignRight ? free : 0
        return [at[0] + left, at[1], label.drawnWidth, at[3]]
    }
    function check(found, wanted, what, parts = [0, 1, 2, 3], most = 1) {
        if (!wanted || parts.some(part => Math.abs(found[part] - wanted[part]) > most)) {
            different.push(`${what}: ${found.map(one => one.toFixed(2))} and not ${wanted}`)
        }
    }
    // A text in the middle of something: how high it is does not matter.
    function checkLine(found, wanted, what) {
        check([found[0], found[1] + found[3] / 2, found[2]], wanted && [wanted[0], wanted[1] + wanted[3] / 2, wanted[2]], what, [0, 1, 2])
    }
    function labelled(place, text) {
        const found = descendants(place, item => item instanceof Label && item.text === text)
        verify(found.length > 0, `no text "${text}"`)
        return found[0]
    }

    // R1: every part is where the prototype has it.
    function test_design_data() {
        return [
            { tag: "home", folder: "" }, { tag: "pictures", folder: "Imagens" }, { tag: "picture", folder: "Imagens", select: 1 },
            { tag: "pictures list", folder: "Imagens", view: "list" }, { tag: "documents", folder: "Documentos" },
            { tag: "documents list", folder: "Documentos", view: "list" }, { tag: "folder", folder: "Documentos/Viagem" },
            { tag: "trash", folder: "trash" }, { tag: "nothing", folder: "Área de trabalho/Projetos/Referências" }
        ]
    }
    function test_design(data) {
        const wanted = prototype[data.tag]
        different = []
        FilePreferences.view = data.view ?? "grid"
        open(data.folder)
        one(FilesPage).clearSelection()
        if (data.select !== undefined) {
            mouseClick(items()[data.select])
            compare(selected(), [wanted.items[data.select].name])
        }
        settle()

        // The frame, which is drawn by another program, is part of the side in the prototype.
        const side = place(one(PlacesSide))
        check([side[0] + side[2]], [wanted.side[0] + wanted.side[2]], "end of the side", [0])
        for (const entry of all(SideItem)) {
            check(place(entry), wanted.places[entry.text + entry.count], entry.text)
        }
        const used = descendants(one(PlacesSide), item => item.height === Theme.usedBarHeight)[0]
        check(place(used), wanted.used[1], "used space")
        check(words(labelled(one(PlacesSide), "Espaço usado")), wanted.used[0], "its name", [0, 1, 3])
        check(place(one(ContentSheet)), wanted.sheet, "sheet")
        for (const name of ["Voltar", "Avançar", "Pasta acima", "Nova pasta", "Ordenar", "Grade", "Lista", "Informações"]) {
            check(place(button(name)), wanted.tools[name], name)
        }
        const address = one(AddressBar)
        check(place(address), wanted.address, "address")
        check(place(one(SearchField)), wanted.search, "search")
        check(place(one(SegmentedControl)), wanted.segments, "view")
        wanted.steps.forEach(([name, area, text]) => {
            const step = descendants(address, item => item.text === name && item.clicked !== undefined)[0]
            verify(step, `step ${name}`)
            check(place(step), area, `step ${name}`)
        })
        check(place(one(FilesPage)), wanted.area, "area")
        check(place(one(FootBar)), wanted.foot, "foot")
        check(place(one(InfoPanel)), wanted.info, "information")
        const name = labelled(one(InfoPanel), wanted.infoName ? app.subjects[0].name : "")
        const picture = descendants(one(InfoPanel), item => item instanceof FilePicture)[0]
        tryVerify(() => picture.hasPicture || data.select === undefined)
        waitForPolish(app)
        // In the prototype the information of the trash does not fit, and takes from the height of the picture.
        if (data.folder !== "trash") {
            check(place(picture), wanted.infoPicture, "picture")
            check(words(name), wanted.infoName, "name in the information")
        }
        // Without something chosen, the prototype tells the size of the whole home too.
        const facts = all(InfoFact)
        const same = data.select !== undefined ? 4 : data.folder === "trash" ? 0 : 1
        verify(facts.length >= same)
        facts.slice(0, same).forEach((fact, index) => {
            const [first, second] = descendants(fact, item => item instanceof Label)
            checkLine(words(first), wanted.facts[index][0], `fact ${first.text}`)
            // Not how wide: it was another time.
            const [left, top, , height] = words(second)
            checkLine([left, top, wanted.facts[index][1][2], height], wanted.facts[index][1], `value of ${first.text}`)
        })
        if (data.select !== undefined) {
            check(place(descendants(one(InfoPanel), item => item instanceof Button)[0]), wanted.open, "open")
        }

        const cards = all(PlaceCard)
        compare(cards.length, wanted.cards.length)
        cards.forEach((card, index) => check(place(card), wanted.cards[index][1], card.text))
        const shown = items()
        const count = data.tag === "home" ? 5 : wanted.items.length
        verify(shown.length >= count)
        wanted.items.slice(0, count).forEach((one, index) => {
            const found = shown[index]
            check(place(found), one.place, one.name)
            if (data.tag === "home") {
                return // Others changed last.
            }
            compare(found.entry.name, one.name)
            tryVerify(() => found.entry.kind !== "image" || descendants(found, item => item instanceof FilePicture)[0].hasPicture)
            check(place(descendants(found, item => item instanceof FilePicture)[0]), one.picture, `picture of ${one.name}`)
            if (data.view === "list") {
                checkLine(words(labelled(found, one.name)), one.text, `name of ${one.name}`)
                checkLine(words(labelled(found, found.kind)), one.facts[0], `type of ${one.name}`)
            } else {
                check(words(labelled(found, one.name)), one.text, `name of ${one.name}`, [0, 1, 2], 1.5)
            }
        })
        if (wanted.titles.length > 0) {
            wanted.titles.forEach(([text, area]) => checkLine(words(labelled(one(FilesHead), text)), area, text))
        }
        if (wanted.empty) {
            compare(shown.length, 0)
            const title = labelled(app.contentItem, "Esta pasta está vazia")
            check([words(title)[0], place(title)[1]], [wanted.empty[0] + (wanted.empty[2] - title.drawnWidth) / 2, wanted.empty[1]], "nothing", [0, 1])
        }
        const bar = all(TrashBar)[0]
        const buttons = bar ? descendants(bar, item => item instanceof Button) : []
        compare(buttons.length, wanted.trash.length)
        wanted.trash.forEach((area, index) => check(place(buttons[index]), area, buttons[index].text))
        compare(different.join("\n"), "")
    }

    // --- What the person does ---

    function overlay(type) {
        const found = descendants(app.contentItem, item => item instanceof type)
        return found[found.length - 1]
    }
    function menuItems() {
        const menu = overlay(MenuContent)
        verify(menu, "no menu")
        return descendants(menu, item => item instanceof MenuItemButton)
    }
    function menuNames() {
        return menuItems().map(item => item.text)
    }
    function pick(text) {
        const found = menuItems().find(item => item.text === text)
        verify(found, `no "${text}" in ${menuNames()}`)
        mouseClick(found)
        tryVerify(() => overlay(MenuContent) === undefined)
    }
    function dialog() {
        tryVerify(() => overlay(DialogBody) !== undefined, 2000, "no question")
        const body = overlay(DialogBody)
        waitForPolish(app)
        return body
    }
    function noDialog() {
        tryVerify(() => overlay(DialogBody) === undefined, 2000, "the question is still there")
    }
    function press(text) {
        const found = descendants(dialog(), item => item.text === text && item.clicked !== undefined)[0]
        verify(found, `no button "${text}"`)
        mouseClick(found)
    }
    function type(text) {
        disk.type(text)
    }
    function message() {
        const card = overlay(AppMessage)
        return card ? descendants(card, item => item instanceof Label)[0].text : ""
    }
    // The right button on something, or on nothing.
    function menuOf(item) {
        if (item) {
            mouseClick(item, item.width / 2, item.height / 2, Qt.RightButton)
        } else {
            const page = one(FilesPage)
            mouseClick(page, page.width - 30, page.height - 12, Qt.RightButton)
        }
        waitForPolish(app)
    }
    function clean() {
        disk.remove("Documentos/Provas")
        disk.makeFolder("Documentos/Provas")
    }
    function openOwn(files) {
        open("")
        clean()
        for (const name of files) {
            if (name.endsWith("/")) {
                disk.makeFolder(`Documentos/Provas/${name}`)
            } else {
                disk.write(`Documentos/Provas/${name}`, `text of ${name}`)
            }
        }
        open("Documentos/Provas")
        tryCompare(app.files, "count", files.length)
        settle()
        one(FilesPage).clearSelection()
        one(FilesPage).focusFiles(false)
    }
    function own() {
        return disk.names("Documentos/Provas")
    }

    // R1: what a search finds, as the prototype shows it.
    function test_search() {
        open("")
        keyClick(Qt.Key_F, Qt.ControlModifier)
        type("SAL")
        tryCompare(app.files, "count", 3)
        settle()
        compare(names(), ["Sal e Sol.ogg", "Salinas à noite.jpg", "Salinas de dia.jpg"])
        verify(one(FilesPage).searching)
        compare(all(PlaceCard).length, 0)
        // Accents do not matter, nor in which folder it is. In a list it is told.
        keyClick(Qt.Key_A, Qt.ControlModifier)
        type("musica")
        tryVerify(() => !app.files.loading && names().join() === "Música")
        keyClick(Qt.Key_A, Qt.ControlModifier)
        type("musicas")
        tryVerify(() => names().length === 0 && descendants(app.contentItem, item => item instanceof Label && item.text === "Nada com “musicas”").length === 1)
        keyClick(Qt.Key_A, Qt.ControlModifier)
        type("compras")
        tryCompare(app.files, "count", 1)
        FilePreferences.view = "list"
        settle()
        compare(items()[0].kind, "~/Documentos")
        // From the field to the results, and from them to the folder.
        keyClick(Qt.Key_Down)
        tryVerify(() => one(FilesArea).activeFocus)
        compare(selected(), ["Lista de compras.txt"])
        menuOf(items()[0])
        verify(menuNames().includes("Mostrar na pasta"))
        pick("Mostrar na pasta")
        settle()
        tryCompare(app.title, "length", "Documentos".length)
        tryVerify(() => selected().join() === "Lista de compras.txt")
        compare(one(SearchField).text, "")

        // In another folder, only there.
        open("Imagens")
        keyClick(Qt.Key_F, Qt.ControlModifier)
        type("compras")
        settle()
        tryVerify(() => descendants(app.contentItem, item => item instanceof Label && item.text === "Tente procurar a partir do Início.").length === 1)
        keyClick(Qt.Key_Escape)
        settle()
        tryCompare(app.files, "count", 10)
    }

    function test_history() {
        // As a new window begins.
        verify(app.visit(Places.home, true))
        settle()
        const [first] = all(PlaceCard).filter(card => card.text === "Documentos")
        mouseClick(first)
        settle()
        compare(app.title, "Documentos")
        verify(button("Voltar").enabled)
        verify(!button("Avançar").enabled)
        item("Viagem")
        mouseDoubleClickSequence(item("Viagem"))
        settle()
        compare(app.title, "Viagem")
        // The keyboard is where the person comes from.
        mouseClick(button("Pasta acima"))
        settle()
        compare(app.title, "Documentos")
        tryVerify(() => app.files.current >= 0 && app.files.entry(app.files.current).name === "Viagem")
        keyClick(Qt.Key_Left, Qt.AltModifier)
        settle()
        compare(app.title, "Viagem")
        keyClick(Qt.Key_Left, Qt.AltModifier)
        settle()
        compare(app.title, "Documentos")
        mouseClick(button("Voltar"))
        settle()
        compare(app.title, "Arquivos")
        verify(!button("Voltar").enabled)
        verify(!button("Pasta acima").enabled)
        keyClick(Qt.Key_Right, Qt.AltModifier)
        settle()
        compare(app.title, "Documentos")
        // A new way forgets the old one.
        open("Imagens")
        verify(!button("Avançar").enabled)
        // By the address.
        const step = descendants(one(AddressBar), item => item.text === "Início" && item.clicked !== undefined)[0]
        mouseClick(step)
        settle()
        compare(app.title, "Arquivos")
        for (const place of ["Área de trabalho", "Documentos", "Downloads", "Imagens", "Vídeos", "Música", "Lixeira", "Início"]) {
            mouseClick(all(SideItem).find(item => item.text === place))
            settle()
            compare(app.title, place === "Início" ? "Arquivos" : place)
            compare(all(SideItem).filter(item => item.checked).map(item => item.text), [place])
        }
    }
    readonly property string selectedNames: app ? app.selection.map(entry => entry.name).join() : ""

    function test_address() {
        open("Imagens")
        keyClick(Qt.Key_L, Qt.ControlModifier)
        const field = descendants(one(AddressBar), item => item instanceof TextLine)[0]
        verify(field.activeFocus || app.activeFocusItem === field || descendants(field, () => true).includes(app.activeFocusItem))
        compare(field.text, "~/Imagens")
        // The letters are the ones of the person, but not a folder that does not exist.
        type("~/documentos/nada")
        keyClick(Qt.Key_Return)
        tryVerify(() => message() !== "")
        compare(message(), "Não encontrei esse endereço")
        compare(app.title, "Imagens")
        keyClick(Qt.Key_A, Qt.ControlModifier)
        type("~/documentos/VIAGEM")
        keyClick(Qt.Key_Return)
        settle()
        compare(app.title, "Viagem")
        keyClick(Qt.Key_L, Qt.ControlModifier)
        type("..")
        keyClick(Qt.Key_Return)
        settle()
        compare(app.title, "Documentos")
        keyClick(Qt.Key_L, Qt.ControlModifier)
        keyClick(Qt.Key_Escape)
        verify(descendants(one(AddressBar), item => item instanceof TextLine).length === 0)
    }

    function test_selection() {
        open("Imagens")
        const all = names()
        mouseClick(items()[0])
        compare(selected(), [all[0]])
        mouseClick(items()[2], 40, 40, Qt.LeftButton, Qt.ControlModifier)
        compare(selected(), [all[0], all[2]])
        mouseClick(items()[5], 40, 40, Qt.LeftButton, Qt.ShiftModifier)
        compare(selected(), all.slice(2, 6))
        mouseClick(items()[3], 40, 40, Qt.LeftButton, Qt.ControlModifier)
        compare(selected(), [all[2], all[4], all[5]])
        // One of them, alone, when the button goes up.
        mouseClick(items()[4])
        compare(selected(), [all[4]])
        keyClick(Qt.Key_A, Qt.ControlModifier)
        compare(selected(), all)
        keyClick(Qt.Key_Escape)
        compare(selected(), [])
        // By keyboard: the lines of the grid have four.
        keyClick(Qt.Key_Home)
        compare(selected(), [all[0]])
        keyClick(Qt.Key_Down)
        compare(selected(), [all[4]])
        keyClick(Qt.Key_Right, Qt.ShiftModifier)
        compare(selected(), [all[4], all[5]])
        keyClick(Qt.Key_End)
        compare(selected(), [all[9]])
        keyClick(Qt.Key_Left, Qt.ControlModifier)
        compare(selected(), [all[9]])
        keyClick(Qt.Key_Space, Qt.ControlModifier)
        compare(selected(), [all[8], all[9]])
        // By the beginning of the name.
        type("sa")
        compare(selected(), ["Salinas à noite.jpg"])
        type("linas d")
        compare(selected(), ["Salinas de dia.jpg"])
        wait(1050)
        type("o")
        compare(selected(), ["Orla à noite.jpg"])

        // Around them, with the pointer.
        const page = one(FilesPage)
        mousePress(page, page.width - 4, 4)
        compare(selected(), [])
        for (let part = 1; part <= 5; ++part) {
            mouseMove(page, page.width - 4 - part * 40, 4 + part * 30, -1, Qt.LeftButton)
        }
        verify(selected().length > 0 && selected().length < all.length)
        verify(selected().includes(all[3]))
        mouseRelease(page, page.width - 204, 154)
        verify(selected().length > 0)
        mouseClick(page, page.width - 4, page.height - 4)
        compare(selected(), [])
    }

    // At the start, only the part that has the keyboard, and never one that is out of sight (found in the virtual machine,
    // spec 0037: what was below went to the trash too).
    function test_selectAllAtTheStart() {
        disk.makeFolder("Compras")
        disk.makeFolder("Projetos")
        open("")
        tryVerify(() => app.files.count >= 2)
        settle()
        const page = one(FilesPage)
        const parts = all(FilesArea).filter(part => part.files.count > 0)
        compare(parts.length, 2)
        const [recent, own] = parts
        const inSight = area => {
            const top = area.mapToItem(page, 0, 0).y
            return top < page.height && top + area.height > 0
        }
        verify(recent.files.count > 0 && own.files.count > 0 && inSight(recent))
        mouseClick(items().find(item => item.entry.name === recent.files.entry(0).name))
        keyClick(Qt.Key_A, Qt.ControlModifier)
        compare(recent.files.selected.length, recent.files.count)
        compare(own.files.selected.length, 0)
        compare(selected().length, recent.files.count)

        own.forceActiveFocus(Qt.TabFocusReason)
        page.scrolled = 0
        keyClick(Qt.Key_A, Qt.ControlModifier)
        compare(recent.files.selected.length, 0)
        compare(own.files.selected.length, own.files.count)
        verify(inSight(own))
        keyClick(Qt.Key_Escape)
        compare(selected(), [])
        disk.remove("Compras")
        disk.remove("Projetos")
    }

    // Who ejects a disc is told about the disc, and not that its folder went away (found in the virtual machine, spec 0037).
    function test_ejectedFolder() {
        services.tell(["discs", "put", "sda", "stick", "32000000000", "ORLA"])
        tryVerify(() => Discs.all.length === 1)
        services.tell(["discs", "open", "sda1"])
        tryVerify(() => Discs.all[0].folder !== "")
        verify(app.visit(Places.urlOf(Discs.all[0].folder), false))
        settle()
        tryVerify(() => message() === "") // Of what was done before.
        const said = []
        Discs.eject(Discs.all[0].id)
        tryVerify(() => {
            const text = message()
            if (text !== "" && !said.includes(text)) {
                said.push(text)
            }
            return Discs.all.length === 0 && one(FilesPage).home && said.includes("Você já pode remover ORLA")
        })
        compare(said, ["Você já pode remover ORLA"])

        // One that is deleted there is still told.
        disk.makeFolder("Documentos/Provas")
        open("Documentos/Provas")
        disk.remove("Documentos/Provas")
        tryVerify(() => message() === "Esta pasta não existe mais")
    }

    // R3 and R6: a new name, in its place.
    function test_rename() {
        openOwn(["Nota.tar.gz", "Outra.txt", "Pasta/"])
        mouseClick(item("Nota.tar.gz"))
        keyClick(Qt.Key_F2)
        const field = descendants(item("Nota.tar.gz"), one => one instanceof TextLine)[0]
        verify(field)
        // What tells its type stays.
        compare(field.selectedText, "Nota")
        type("Ação 1")
        keyClick(Qt.Key_Return)
        tryVerify(() => disk.has("Documentos/Provas/Ação 1.tar.gz"))
        tryVerify(() => names().includes("Ação 1.tar.gz"))
        tryCompare(suite, "selectedNames", "Ação 1.tar.gz")
        verify(one(FilesArea).activeFocus)

        keyClick(Qt.Key_F2)
        type("x")
        keyClick(Qt.Key_Escape)
        compare(descendants(one(FilesArea), one => one instanceof TextLine).length, 0)
        verify(disk.has("Documentos/Provas/Ação 1.tar.gz"))
        verify(one(FilesArea).activeFocus)

        // The menu of the field is a part of writing in it.
        keyClick(Qt.Key_F2)
        const writer = descendants(one(FilesArea), one => one instanceof TextLine)[0]
        mouseClick(writer, 10, writer.height / 2, Qt.RightButton)
        pick("Selecionar tudo")
        verify(writer.activeFocus)
        compare(writer.selectedText, "Ação 1.tar.gz")
        keyClick(Qt.Key_Escape)

        // The name of another one is not taken from it, as in the prototype, and is seen at once.
        keyClick(Qt.Key_F2)
        keyClick(Qt.Key_A, Qt.ControlModifier)
        type("Outra.txt")
        keyClick(Qt.Key_Return)
        tryCompare(suite, "selectedNames", "Outra 2.txt")
        compare(disk.read("Documentos/Provas/Outra.txt"), "text of Outra.txt")
        compare(disk.read("Documentos/Provas/Outra 2.txt"), "text of Nota.tar.gz")
        // Only the letters in capitals.
        mouseClick(item("Pasta"))
        keyClick(Qt.Key_F2)
        type("pasta")
        keyClick(Qt.Key_Return)
        tryVerify(() => disk.has("Documentos/Provas/pasta"))
        compare(own().length, 3)
        // The folders that every person has keep their name.
        open("")
        menuOf(all(PlaceCard)[1])
        const renaming = menuItems().find(item => item.text === "Renomear")
        verify(renaming && !renaming.enabled)
        keyClick(Qt.Key_Escape)
    }

    // Another program makes and changes files in the meantime.
    function test_renameWhileTheFolderChanges() {
        openOwn(["Meio.txt", "Zebra.txt"])
        mouseClick(item("Meio.txt"))
        keyClick(Qt.Key_F2)
        const field = descendants(one(FilesArea), one => one instanceof TextLine)[0]
        type("Come")
        disk.write("Documentos/Provas/Antes.txt", "new")
        disk.write("Documentos/Provas/Meio.txt", "longer than it was before")
        wait(700)
        verify(field.activeFocus)
        compare(field.text, "Come.txt")
        type("ço")
        keyClick(Qt.Key_Return)
        tryVerify(() => disk.has("Documentos/Provas/Começo.txt"))
        tryCompare(suite, "selectedNames", "Começo.txt")
        tryCompare(app.files, "count", 3)
        verify(!app.files.held)
        // Out of sight there is no field, and the list goes on.
        keyClick(Qt.Key_F2)
        verify(app.files.held)
        app.trip.go(disk.url("Documentos"))
        tryVerify(() => !app.files.loading && names().includes("Provas"))
        verify(!app.files.held)
    }
    // The folders that every person has stay where they are, and the question is only about the other one.
    function test_eraseNamesWhatGoes() {
        open("")
        disk.write("Documentos soltos.txt", "text")
        keyClick(Qt.Key_F, Qt.ControlModifier)
        type("documentos")
        tryVerify(() => !app.files.loading && names().includes("Documentos") && names().includes("Documentos soltos.txt"))
        settle()
        mouseClick(item("Documentos"))
        mouseClick(item("Documentos soltos.txt"), undefined, undefined, Qt.LeftButton, Qt.ControlModifier)
        compare(selected().length, 2)
        keyClick(Qt.Key_Delete, Qt.ShiftModifier)
        compare(dialog().title, "Excluir “Documentos soltos.txt” de vez?")
        press("Excluir")
        tryVerify(() => !disk.has("Documentos soltos.txt"))
        verify(disk.has("Documentos"))
    }
    function test_new() {
        openOwn(["Nota.txt"])
        keyClick(Qt.Key_N, Qt.ControlModifier | Qt.ShiftModifier)
        tryVerify(() => disk.has("Documentos/Provas/Nova pasta"))
        tryVerify(() => descendants(one(FilesArea), item => item instanceof TextLine).length === 1)
        type("Projetos")
        keyClick(Qt.Key_Return)
        tryVerify(() => disk.has("Documentos/Provas/Projetos"))
        menuOf(null)
        compare(menuNames(), ["Nova pasta", "Novo documento de texto", "Colar", "Selecionar tudo", "Ver em lista", "Propriedades"])
        pick("Novo documento de texto")
        tryVerify(() => disk.has("Documentos/Provas/Novo documento.txt"))
        tryVerify(() => descendants(one(FilesArea), item => item instanceof TextLine).length === 1)
        // Where the pointer goes next, the name is taken as it is.
        const page = one(FilesPage)
        mouseClick(page, page.width - 4, page.height - 4)
        tryCompare(suite, "selectedNames", "")
        compare(own().sort(), ["Nota.txt", "Novo documento.txt", "Projetos"])
        // At the start, among the documents.
        open("")
        mouseClick(button("Nova pasta"))
        tryVerify(() => disk.has("Documentos/Nova pasta"))
        settle()
        compare(app.title, "Documentos")
        tryVerify(() => descendants(one(FilesArea), item => item instanceof TextLine).length === 1)
        keyClick(Qt.Key_Escape)
        disk.remove("Documentos/Nova pasta")
    }

    // R3: copied, cut, pasted and duplicated.
    function test_copyAndPaste() {
        openOwn(["Nota.txt", "Pasta/"])
        mouseClick(item("Nota.txt"))
        keyClick(Qt.Key_C, Qt.ControlModifier)
        tryVerify(() => message() === "Copiado: 1 item")
        mouseDoubleClickSequence(item("Pasta"))
        settle()
        compare(app.title, "Pasta")
        keyClick(Qt.Key_V, Qt.ControlModifier)
        tryVerify(() => disk.has("Documentos/Provas/Pasta/Nota.txt"))
        verify(disk.has("Documentos/Provas/Nota.txt"))
        tryCompare(suite, "selectedNames", "Nota.txt")
        keyClick(Qt.Key_Backspace)
        settle()
        menuOf(item("Nota.txt"))
        compare(menuNames(), ["Abrir", "Abrir com…", "Recortar", "Copiar", "Duplicar", "Renomear", "Mover para a lixeira", "Propriedades"])
        pick("Duplicar")
        tryVerify(() => disk.has("Documentos/Provas/Nota 2.txt"))
        tryCompare(suite, "selectedNames", "Nota 2.txt")
        // What was cut is lighter until it is pasted.
        keyClick(Qt.Key_X, Qt.ControlModifier)
        tryVerify(() => item("Nota 2.txt").leaving)
        verify(disk.has("Documentos/Provas/Nota 2.txt"))
        menuOf(item("Pasta"))
        compare(menuNames(), ["Abrir", "Abrir em nova janela", "Recortar", "Copiar", "Colar aqui dentro", "Duplicar", "Renomear", "Mover para a lixeira", "Propriedades"])
        pick("Colar aqui dentro")
        tryVerify(() => disk.has("Documentos/Provas/Pasta/Nota 2.txt"))
        tryVerify(() => !disk.has("Documentos/Provas/Nota 2.txt"))
        // Only once.
        compare(FileClipboard.files.length, 0)
        // Two at a time, in the same folder.
        keyClick(Qt.Key_A, Qt.ControlModifier)
        keyClick(Qt.Key_C, Qt.ControlModifier)
        keyClick(Qt.Key_V, Qt.ControlModifier)
        tryCompare(app.files, "count", 4)
        compare(own().sort(), ["Nota 2.txt", "Nota.txt", "Pasta", "Pasta 2"])
        verify(disk.has("Documentos/Provas/Pasta 2/Nota.txt"))
    }

    // R4: nothing is lost without a decision.
    function test_conflict() {
        openOwn(["A.txt", "B.txt", "C.txt", "Pasta/"])
        for (const name of ["A.txt", "B.txt", "C.txt"]) {
            disk.write(`Documentos/Provas/Pasta/${name}`, "old")
        }
        const paste = () => {
            keyClick(Qt.Key_C, Qt.ControlModifier)
            menuOf(item("Pasta"))
            pick("Colar aqui dentro")
        }
        mouseClick(item("A.txt"))
        paste()
        const question = dialog()
        compare(question.title, "Já existe “A.txt” nesta pasta")
        verify(descendants(question, item => item instanceof Label && item.text === "O novo vai se chamar “A 2.txt”.").length === 1)
        // Alone, there are no others to decide.
        compare(descendants(question, item => item instanceof Switch).length, 0)
        keyClick(Qt.Key_Return)
        noDialog()
        tryVerify(() => disk.has("Documentos/Provas/Pasta/A 2.txt"))
        compare(disk.read("Documentos/Provas/Pasta/A.txt"), "old")

        keyClick(Qt.Key_Escape)
        mouseClick(item("A.txt"))
        mouseClick(item("C.txt"), 40, 40, Qt.LeftButton, Qt.ShiftModifier)
        paste()
        dialog()
        press("Substituir")
        verify(descendants(dialog(), item => item instanceof Label && item.text === "O que já está lá será perdido.").length === 1)
        press("Continuar")
        tryVerify(() => disk.read("Documentos/Provas/Pasta/A.txt") === "text of A.txt")
        tryCompare(dialog(), "title", "Já existe “B.txt” nesta pasta")
        compare(disk.read("Documentos/Provas/Pasta/B.txt"), "old")
        press("Pular")
        mouseClick(descendants(dialog(), item => item instanceof Switch)[0])
        press("Continuar")
        noDialog()
        tryVerify(() => !FileOperations.busy)
        compare(disk.read("Documentos/Provas/Pasta/B.txt"), "old")
        compare(disk.read("Documentos/Provas/Pasta/C.txt"), "old")
        // Closing the question is to leave everything as it is.
        mouseClick(item("B.txt"))
        paste()
        dialog()
        keyClick(Qt.Key_Escape)
        noDialog()
        tryVerify(() => !FileOperations.busy)
        compare(disk.read("Documentos/Provas/Pasta/B.txt"), "old")
        compare(disk.names("Documentos/Provas/Pasta").length, 4)
    }

    // R8: what takes long is told at the foot, and can be stopped there. What was there stays whole.
    function test_progress() {
        openOwn(["Muitos/", "Destino/"])
        const many = 60000
        for (let i = 0; i < many; ++i) {
            disk.write(`Documentos/Provas/Muitos/${i}.txt`, "x")
        }
        tryVerify(() => message() === "") // Of what was done before.
        const foot = one(FootBar)
        const told = () => descendants(foot, item => item instanceof Label).map(label => label.text).filter(Boolean)
        compare(told(), ["2 itens"])
        FileOperations.copy([disk.url("Documentos/Provas/Muitos")], disk.url("Documentos/Provas/Destino"))
        tryVerify(() => told().some(text => text.startsWith("Copiando…")), 4000)
        verify(FileOperations.busy)
        const stop = button("Cancelar")
        verify(reader.read(stop).name === "Cancelar")
        mouseClick(stop)
        tryVerify(() => !FileOperations.busy, 2000)
        tryVerify(() => told().join() === "2 itens")
        compare(disk.names("Documentos/Provas/Muitos").length, many)
        verify(disk.names("Documentos/Provas/Destino/Muitos").length < many)
        compare(message(), "")
    }

    // R5: to the trash, back from it, and out of it for good.
    function test_trash() {
        openOwn(["Um.txt", "Dois.txt", "Três.txt"])
        const before = TrashCan.count
        mouseClick(item("Um.txt"))
        keyClick(Qt.Key_Delete)
        tryVerify(() => !disk.has("Documentos/Provas/Um.txt"))
        tryCompare(TrashCan, "count", before + 1)
        mouseClick(item("Dois.txt"))
        menuOf(item("Dois.txt"))
        pick("Mover para a lixeira")
        tryCompare(TrashCan, "count", before + 2)
        const side = all(SideItem).find(item => item.text === "Lixeira")
        tryCompare(side, "count", String(before + 2))

        open("trash")
        tryCompare(app.files, "count", before + 2)
        settle()
        // Something in the trash does not open, and its question can bring it back.
        mouseDoubleClickSequence(item("Um.txt"))
        compare(dialog().title, "Este item está na lixeira")
        press("Restaurar")
        noDialog()
        tryVerify(() => disk.read("Documentos/Provas/Um.txt") === "text of Um.txt")
        tryCompare(app.files, "count", before + 1)

        mouseClick(item("Dois.txt"))
        menuOf(item("Dois.txt"))
        compare(menuNames(), ["Restaurar", "Propriedades", "Excluir de vez"])
        pick("Excluir de vez")
        const question = dialog()
        compare(question.title, "Excluir “Dois.txt” de vez?")
        verify(question.danger)
        // Who presses Enter without reading loses nothing.
        compare(app.activeFocusItem.text, "Cancelar")
        keyClick(Qt.Key_Return)
        noDialog()
        compare(TrashCan.count, before + 1)
        keyClick(Qt.Key_Delete)
        press("Excluir")
        noDialog()
        tryCompare(TrashCan, "count", before)
        verify(!disk.has("Documentos/Provas/Dois.txt"))

        // The folder where it was is made again.
        open("Documentos/Provas")
        mouseClick(item("Três.txt"))
        keyClick(Qt.Key_Delete)
        tryCompare(TrashCan, "count", before + 1)
        open("trash")
        mouseClick(item("Três.txt"))
        mouseClick(descendants(one(TrashBar), item => item instanceof Button)[0])
        tryVerify(() => disk.has("Documentos/Provas/Três.txt"))

        // Without the trash in between, only with a question.
        open("Documentos/Provas")
        mouseClick(item("Três.txt"))
        keyClick(Qt.Key_Delete, Qt.ShiftModifier)
        compare(dialog().title, "Excluir “Três.txt” de vez?")
        press("Excluir")
        tryVerify(() => !disk.has("Documentos/Provas/Três.txt"))
        compare(TrashCan.count, before)
    }
    function test_emptyTheTrash() {
        openOwn(["Um.txt"])
        mouseClick(item("Um.txt"))
        keyClick(Qt.Key_Delete)
        tryVerify(() => TrashCan.count === 2)
        open("trash")
        mouseClick(descendants(one(TrashBar), item => item instanceof Button)[1])
        compare(dialog().title, "Esvaziar a lixeira?")
        press("Esvaziar")
        tryCompare(TrashCan, "count", 0)
        settle()
        compare(all(TrashBar).length, 0)
        verify(labelled(app.contentItem, "A lixeira está vazia"))
        // For the others that come after this one.
        disk.write("Rascunho antigo.txt", "Pode apagar.")
        open("")
        tryVerify(() => names().includes("Rascunho antigo.txt"))
        one(FilesPage).focusFiles(false)
        FileOperations.trash([disk.url("Rascunho antigo.txt")])
        tryCompare(TrashCan, "count", 1)
    }

    // R2: what others do is seen here.
    function test_outsideChanges() {
        openOwn(["Nota.txt"])
        disk.write("Documentos/Provas/De fora.txt", "x")
        tryVerify(() => names().includes("De fora.txt"), 1000)
        disk.remove("Documentos/Provas/Nota.txt")
        tryVerify(() => !names().includes("Nota.txt"), 1000)
        // Nothing here is chosen because of that.
        compare(selected(), [])
        disk.remove("Documentos/Provas")
        tryVerify(() => message() === "Esta pasta não existe mais", 2000)
        settle()
        compare(app.title, "Arquivos")
    }
    function test_closedFolder() {
        openOwn(["Fechada/"])
        disk.close("Documentos/Provas/Fechada", true)
        open("Documentos/Provas/Fechada")
        tryVerify(() => descendants(app.contentItem, item => item instanceof Label && item.text === "Você não tem permissão para ver esta pasta").length === 1)
        disk.close("Documentos/Provas/Fechada", false)
    }

    function test_hidden() {
        openOwn(["Nota.txt"])
        disk.write("Documentos/Provas/.oculto", "x")
        wait(300)
        compare(names(), ["Nota.txt"])
        keyClick(Qt.Key_H, Qt.ControlModifier)
        tryCompare(app.files, "count", 2)
        keyClick(Qt.Key_H, Qt.ControlModifier)
        tryCompare(app.files, "count", 1)
    }

    function test_viewAndSorting() {
        open("Imagens")
        mouseClick(button("Lista"))
        compare(FilePreferences.view, "list")
        settle()
        compare(all(FilesHead).length, 1)
        keyClick(Qt.Key_Home)
        compare(selected(), [names()[0]])
        keyClick(Qt.Key_Down)
        compare(selected(), [names()[1]])
        // By its titles, and by its menu.
        mouseClick(labelled(one(FilesHead), "Tipo"))
        compare(FilePreferences.sorting, "type")
        mouseClick(button("Ordenar"))
        waitForPolish(app)
        compare(menuNames(), ["Nome", "Tipo", "Mais recentes", "Tamanho", "Mostrar ocultos"])
        compare(menuItems().filter(item => item.checked).map(item => item.text), ["Tipo"])
        pick("Tamanho")
        compare(FilePreferences.sorting, "size")
        settle()
        const sizes = []
        for (let row = 0; row < app.files.count; ++row) {
            sizes.push(app.files.entry(row).size)
        }
        compare(sizes, [...sizes].sort((a, b) => b - a))
        mouseClick(button("Informações"))
        verify(!FilePreferences.info)
        compare(all(InfoPanel).length, 0)
        settle()
        // With more place there are two more things about each one.
        compare(descendants(one(FilesHead), item => item instanceof Label).map(label => label.text), ["Nome", "Tipo", "Modificado", "Tamanho ↓"])
        mouseClick(button("Grade"))
        settle()
        compare(all(FilesHead).length, 0)
    }

    // Nobody tells what changes inside of a folder that is not open, so it is counted again when the person comes back.
    function test_itemsOfFolder() {
        openOwn(["Nota.txt", "Pasta/"])
        disk.write("Documentos/Provas/Pasta/1.txt", "x")
        const told = () => all(InfoFact).find(fact => fact.name === "Conteúdo")?.value
        mouseClick(item("Pasta"))
        tryVerify(() => told() === "1 item")
        disk.write("Documentos/Provas/Pasta/2.txt", "x")
        const other = Qt.createQmlObject("import QtQuick; Window { visible: true }", suite)
        other.requestActivate()
        tryCompare(app, "active", false)
        app.requestActivate()
        tryCompare(app, "active", true)
        other.destroy()
        tryVerify(() => told() === "2 itens")
        // And after what is done here.
        FileOperations.copy([disk.url("Documentos/Provas/Nota.txt")], disk.url("Documentos/Provas/Pasta"))
        tryVerify(() => told() === "3 itens")
        FilePreferences.view = "list"
        tryVerify(() => item("Pasta").size === "3 itens")
        keyClick(Qt.Key_Return, Qt.AltModifier)
        const question = dialog()
        tryVerify(() => descendants(question, one => one instanceof Label && one.text === "3 itens").length === 1)
        keyClick(Qt.Key_Escape)
        noDialog()
    }

    function test_information() {
        openOwn(["Nota.txt", "Pasta/"])
        const facts = () => all(InfoFact).map(fact => [fact.name, fact.value])
        const value = name => facts().find(([one]) => one === name)?.[1]
        compare(value("Tipo"), "Pasta")
        compare(value("Conteúdo"), "2 itens")
        mouseClick(item("Nota.txt"))
        compare(value("Tipo"), "Documento de texto")
        compare(value("Tamanho"), "16 B")
        compare(value("Local"), "~/Documentos/Provas")
        verify(value("Modificado").startsWith("Hoje, "))
        keyClick(Qt.Key_A, Qt.ControlModifier)
        compare(value("Itens selecionados"), "2")
        tryVerify(() => value("Tamanho") === "16 B")
        keyClick(Qt.Key_Escape)
        mouseClick(item("Nota.txt"))
        keyClick(Qt.Key_Return, Qt.AltModifier)
        const question = dialog()
        verify(descendants(question, item => item instanceof Label && item.text === "Leitura e escrita").length === 1)
        keyClick(Qt.Key_Escape)
        noDialog()
        verify(one(FilesArea).activeFocus)
    }

    // R12: who opens it, or the question about that. No program is ever run by this.
    // Spec 0033: only for what may be a picture, and what it does is told by the copy that it makes.
    function test_wallpaper() {
        const before = Desktop.wallpaper
        open("Imagens")
        menuOf(item("Dunas de dia.jpg"))
        verify(menuNames().includes("Usar como papel de parede"))
        pick("Usar como papel de parede")
        tryVerify(() => message() === "Papel de parede alterado", 10000)
        verify(Desktop.wallpaper.startsWith("own-"))
        verify(String(Wallpapers.picture(Desktop.wallpaper, false)).endsWith(`/orla/wallpapers/${Desktop.wallpaper}.jpg`))
        // Two at once are not one.
        mouseClick(item("Dunas à noite.jpg"), 40, 40, Qt.LeftButton, Qt.ControlModifier)
        menuOf(item("Dunas à noite.jpg"))
        verify(!menuNames().includes("Usar como papel de parede"))
        keyClick(Qt.Key_Escape)
        Desktop.wallpaper = before
    }
    function test_openWith() {
        openOwn(["Nota.txt", "programa.sh"])
        mouseClick(item("Nota.txt"))
        menuOf(item("Nota.txt"))
        pick("Abrir com…")
        const question = dialog()
        compare(question.title, "Abrir “Nota.txt” com")
        // This computer of the test has none.
        verify(descendants(question, item => item instanceof Label && item.text === "Nenhum aplicativo deste computador abre arquivos.").length === 1)
        keyClick(Qt.Key_Escape)
        noDialog()
    }

    // R13: with the keyboard alone, everything is reached, in a circle, and always seen.
    function test_tab() {
        openOwn(["Nota.txt"])
        const seen = []
        let first = null
        for (let count = 0; count < 60; ++count) {
            keyClick(Qt.Key_Tab)
            const item = app.activeFocusItem
            verify(item && item.visible && item.width > 0, `the focus is lost after ${seen}`)
            const name = reader.read(item).name
            if (first === null) {
                first = item
            } else if (item === first) {
                break
            }
            verify(name, `something without a name after ${seen}`)
            seen.push(name)
        }
        for (const name of ["Documentos", "Voltar", "Nova pasta", "Ordenar", "Informações", "Nota.txt"]) {
            verify(seen.includes(name) || (name === "Voltar" && !button("Voltar").enabled), `${name} is not in ${seen}`)
        }
    }
    function test_reader() {
        open("Imagens")
        const first = reader.read(items()[0])
        compare(first.role, "ListItem")
        compare(first.name, "Corrente à noite.jpg")
        verify(first.description.startsWith("Imagem, Hoje, "))
        verify(!first.selected)
        mouseClick(items()[0])
        verify(reader.read(items()[0]).selected)
        compare(reader.read(one(FilesArea)).role, "List")
        compare(reader.read(one(FilesArea)).name, "Arquivos")
        for (const part of descendants(app.contentItem, item => item.clicked !== undefined || item instanceof SearchField)) {
            verify(reader.read(part).name !== "", `no name: ${part}`)
        }
    }

    // Every width that the window can have, with the texts of every size: nothing goes over anything else.
    function test_sizes_data() {
        const result = []
        for (const width of [360, 520, 700, 880, 910, 1200, 1900]) {
            for (const scale of [85, 100, 135]) {
                result.push({ tag: `${width} at ${scale}%`, width: width, scale: scale })
            }
        }
        return result
    }
    function test_sizes(data) {
        Appearance.textScale = data.scale
        app.width = data.width
        tryCompare(app.contentItem, "width", data.width)
        for (const folder of ["", "Imagens", "Área de trabalho/Projetos/Referências", "trash"]) {
            for (const view of ["grid", "list"]) {
                FilePreferences.view = view
                open(folder)
                const bar = one(ToolBar)
                const tools = descendants(bar, item => item instanceof T.Control && item.width > 0).map(place).sort((a, b) => a[0] - b[0])
                for (let i = 1; i < tools.length; ++i) {
                    const inside = tools[i][0] + tools[i][2] <= tools[i - 1][0] + tools[i - 1][2] + .5
                    verify(inside || tools[i][0] >= tools[i - 1][0] + tools[i - 1][2] - .5, `${tools[i]} is over ${tools[i - 1]}`)
                }
                verify(tools[tools.length - 1][0] + tools[tools.length - 1][2] <= data.width + Theme.frameSide)
                // What the address shows has letters, and the folder itself is always there.
                const steps = descendants(one(AddressBar), item => item instanceof T.AbstractButton)
                verify(steps.length > 0 && steps[steps.length - 1].text === (folder === "" ? "Início" : folder === "trash" ? "Lixeira" : folder.split("/").pop()))
                verify(steps.every(step => step.width >= 2 * Theme.crumbPadding + Theme.crumbLeast), steps.map(step => step.width).join())
                const page = one(FilesPage)
                verify(page.width >= Theme.fileTileWidth && page.height > 0)
                const shown = items().map(item => ({ item: item, at: item.mapToItem(app.contentItem, Qt.rect(0, 0, item.width, item.height)) }))
                for (const { item, at } of shown) {
                    verify(at.x >= 0 && at.right <= app.width, `${item.entry.name} is outside`)
                    for (const other of shown) {
                        verify(other.item === item || at.right <= other.at.x + .1 || other.at.right <= at.x + .1 || at.bottom <= other.at.y + .1 || other.at.bottom <= at.y + .1,
                            `${item.entry.name} is over ${other.item.entry.name}`)
                    }
                }
                for (const label of descendants(one(FootBar), item => item instanceof Label)) {
                    verify(!label.truncated, label.text)
                }
            }
        }
        Appearance.textScale = 100
    }

    // R10: many files. Only what is seen is made.
    function test_many() {
        clean()
        for (let i = 0; i < 10000; ++i) {
            disk.write(`Documentos/Provas/Arquivo ${i}.txt`, "")
        }
        const started = Date.now()
        open("Documentos/Provas")
        tryCompare(app.files, "count", 10000, 5000)
        const took = Date.now() - started
        console.info(`10000 files in ${took} ms`)
        settle()
        for (const view of ["grid", "list"]) {
            FilePreferences.view = view
            settle()
            verify(one(FilesArea).slots < 100, `${one(FilesArea).slots} are made`)
            keyClick(Qt.Key_End)
            compare(selected(), ["Arquivo 9999.txt"])
            waitForPolish(app)
            verify(items().some(item => item.entry.name === "Arquivo 9999.txt"))
            const jumped = Date.now()
            keyClick(Qt.Key_Home)
            compare(selected(), ["Arquivo 0.txt"])
            waitForPolish(app)
            verify(Date.now() - jumped < 1000, `${Date.now() - jumped} ms to the other end`)
            verify(one(FilesArea).slots < 100, `${one(FilesArea).slots} are made`)
        }
        open("")
        clean()
    }
}
