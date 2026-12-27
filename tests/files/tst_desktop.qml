import QtQuick
import QtTest
import Orla
import Orla.Files
import Orla.Services
import Orla.Settings
import Orla.Shell

// Spec 0026: the files on the desktop, on the dock, in the launcher and in the menus, over a home that is only of this
// test: beside of the prototype, by keyboard, with the pointer, and as an assistive program reads them. Dragging needs a
// compositor: tests/shell/test_desktop.py.
TestCase {
    id: suite

    readonly property string mesa: "Área de trabalho"
    // What is not where the prototype has it.
    property var different: []
    property var works: null
    property var lists: null
    property var icons: null

    name: "Desktop"
    when: windowShown
    width: 1440
    height: 900
    visible: true

    Component { id: spyType; SignalSpy {} }
    Component { id: worksType; FileWorks {} }
    Component { id: listsType; MenuLists { works: suite.works } }
    Component { id: iconsType
        DesktopIcons {
            property var menus: []

            width: suite.width
            height: suite.height
            metrics: samples.layout("ilhas")
            onOpened: entries => suite.works.open(entries, null)
            onMenuWanted: (entries, x, y, byKeyboard) => menus.push({ names: entries.map(one => one.name), x: x, y: y, byKeyboard: byKeyboard })
            onPutWanted: (files, folder, action) => Errands.put(files, folder, action)
            onRenamed: (file, name) => FileOperations.rename(file, name)
            Keys.onPressed: event => event.accepted = suite.works.press(event, null)
        }
    }
    Component { id: dockType
        DockContent {
            width: suite.width
            height: 160
            y: suite.height - height
            metrics: samples.layout("ilhas")
            entries: samples.dock
            desktops: samples.desktops
            desktopCount: 2
            currentDesktop: "1"
            time: "09:41"
            date: "22/12"
            stateSymbols: ["vol"]
        }
    }
    Component { id: launcherType
        LauncherContent {
            id: launcher

            width: implicitWidth
            height: implicitHeight
            favorites: samples.favorites
            applications: search === "a" ? samples.search("Application").slice(0, 11) : samples.search(search)
            files: finder.first
            looking: finder.loading

            FileSearch {
                id: finder

                folder: Places.home
                text: launcher.search
                limit: Theme.launcherFiles
            }
        }
    }
    Component { id: questionType; QuestionContent { x: 800; width: implicitWidth; height: implicitHeight } }
    Component { id: meterType; MeterContent {} }

    function init() {
        // KIO says these of the root of the system, where nobody can make a trash, and of what a person canceled. The others
        // are about the compositor, which is not here.
        failOnWarning(/^(?!Creating trash for "\/" failed|An error occurred during write|This compositor has no global shortcuts|Failed to create wl_display)/)
        Theme.motionRequested = false
        Desktop.iconSize = "m"
        Desktop.iconsAligned = true
        different = []
        // Those of the last test end after everything that uses them.
        lists?.destroy()
        works?.destroy()
        wait(0)
        disk.remove("../state/orla-iconsstaterc")
        works = worksType.createObject(suite)
        lists = listsType.createObject(suite)
        mouseMove(suite, 700, 450)
    }
    function cleanup() {
        icons = null
        Theme.textScale = 100
        tryVerify(() => !FileOperations.busy)
        for (const name of disk.names(mesa)) {
            if (name !== "Comece aqui.txt" && name !== "Projetos") {
                disk.remove(`${mesa}/${name}`)
            }
        }
        disk.write(`${mesa}/Comece aqui.txt`, "Boas-vindas ao Orla\n")
        disk.clearClipboard()
    }

    function make(type, properties) {
        const item = createTemporaryObject(type, suite, properties || {})
        verify(item)
        waitForRendering(item)
        return item
    }
    function spyOn(target, signalName) {
        return createTemporaryObject(spyType, suite, { target: target, signalName: signalName })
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
    function focused() {
        return suite.Window.activeFocusItem
    }
    // The desktop with these files besides of the two of before.
    function open(...names) {
        names.forEach(name => disk.write(`${mesa}/${name}`, name))
        icons = make(iconsType)
        works.icons = icons
        settle(names.length + 2)
        icons.forceActiveFocus()
    }
    function settle(count) {
        tryVerify(() => !icons.files.loading && icons.files.count === count)
        waitForPolish(suite.Window.window)
        wait(0)
        waitForPolish(suite.Window.window)
    }
    function tiles() {
        return descendants(icons, item => item instanceof DesktopIcon)
    }
    function tile(name) {
        const found = tiles().find(one => one.name === name)
        verify(found, `there is no "${name}" among ${tiles().map(one => one.name)}`)
        return found
    }
    function url(name) {
        return disk.url(`${mesa}/${name}`)
    }
    // In cells.
    function cells() {
        const result = {}
        tiles().forEach(one => {
            const place = one.mapToItem(icons, 0, 0)
            result[one.name] = `${(place.x - Theme.desktopIconsLeft - icons.metrics.insetLeft) / icons.cellWidth},`
                + `${(place.y - Theme.desktopIconsTop - icons.metrics.insetTop) / icons.cellHeight}`
        })
        return result
    }
    function selected() {
        return icons.selection.map(entry => entry.name)
    }
    function click(name, button = Qt.LeftButton, modifiers = Qt.NoModifier) {
        const one = tile(name)
        mouseClick(one, one.width / 2, 30, button, modifiers)
    }
    function check(found, wanted, what, parts = [0, 1, 2, 3], most = 1) {
        if (!wanted || parts.some(part => Math.abs(found[part] - wanted[part]) > most)) {
            different.push(`${what}: ${found.map(one => one.toFixed(2))} and not ${wanted}`)
        }
    }
    function place(item, inside) {
        const at = item.mapToItem(inside, 0, 0)
        return [at.x, at.y, item.width, item.height]
    }
    function labels(items) {
        return items.map(item => item.separator ? "-" : item.label)
    }
    function choose(items, label) {
        const found = items.find(item => item.label === label)
        verify(found, `no "${label}" in ${labels(items)}`)
        verify(!found.disabled, `"${label}" cannot be used`)
        found.run()
    }

    // R1: each icon, its picture and its name are where the prototype has them.
    function test_design_data() {
        const rows = [{ tag: "icons s", style: "ilhas", size: "s", width: 1440, height: 900 },
            { tag: "icons l", style: "ilhas", size: "l", width: 1440, height: 900 }]
        for (const style of ["ilhas", "horizonte", "leme", "farol", "cais", "estibordo"]) {
            for (const [width, height] of [[1280, 800], [1440, 900], [1920, 1080], [2560, 1080]]) {
                rows.push({ tag: `icons ${style} ${width}x${height}`, style: style, size: "m", width: width, height: height })
            }
        }
        return rows
    }
    function test_design(data) {
        Desktop.iconSize = data.size
        disk.write(`${mesa}/Navegador`, "")
        disk.write(`${mesa}/Galeria`, "")
        icons = make(iconsType, { width: data.width, height: data.height, metrics: samples.layoutAt(data.style, data.width, data.height) })
        settle(4)
        const names = ["Comece aqui.txt", "Projetos", "Navegador", "Galeria"]
        // Away from there first, because a place that is taken is not given twice.
        names.forEach((name, i) => icons.places.putAt([url(name)], Qt.point((5.5 + i) * icons.cellWidth, .4 * icons.cellHeight)))
        names.forEach((name, i) => icons.places.putAt([url(name)], Qt.point(.5 * icons.cellWidth, (i + .4) * icons.cellHeight)))
        waitForPolish(suite.Window.window)
        const wanted = prototypeShell[data.tag].icons
        compare(wanted.length, 4)
        for (const one of wanted) {
            const found = tile(one.name)
            check(place(found, icons), one.place, `${data.tag} ${one.name}`)
            const picture = descendants(found, item => item instanceof FilePicture)[0]
            check(place(picture, icons), one.picture, `${data.tag} ${one.name}, picture`)
            const label = descendants(found, item => item instanceof Label && item.text === one.name)[0]
            const at = place(label, icons)
            check([at[0] + (label.width - label.drawnWidth) / 2, at[1], label.drawnWidth], one.text, `${data.tag} ${one.name}, name`, [0, 1, 2], 1.5)
        }
        compare(different.join("\n"), "")
    }

    // R4 and R10: what a person hears, and every key.
    function test_keyboard() {
        open("Lista.txt", "Zebra.txt")
        const list = descendants(icons, item => item.Accessible.role === Accessible.List)[0]
        compare(reader.read(list).name, "Área de trabalho")
        compare(cells(), { "Projetos": "0,0", "Comece aqui.txt": "0,1", "Lista.txt": "0,2", "Zebra.txt": "0,3" })
        keyClick(Qt.Key_Home)
        compare(selected(), ["Projetos"])
        compare(reader.read(focused()).name, "Projetos")
        compare(reader.read(focused()).description, "Pasta")
        verify(reader.read(focused()).selected)
        keyClick(Qt.Key_Down)
        keyClick(Qt.Key_Down, Qt.ShiftModifier)
        compare(selected(), ["Comece aqui.txt", "Lista.txt"])
        keyClick(Qt.Key_End)
        compare(selected(), ["Zebra.txt"])
        keyClick("l")
        compare(selected(), ["Lista.txt"])
        keyClick(Qt.Key_A, Qt.ControlModifier)
        compare(selected().length, 4)
        keyClick(Qt.Key_Escape)
        compare(selected(), [])
        // Its menu is under it, and that of the desktop at the first icon.
        keyClick(Qt.Key_Menu)
        compare(icons.menus[0].names, [])
        keyClick("l")
        keyClick(Qt.Key_Menu)
        compare(icons.menus[1].names, ["Lista.txt"])
        verify(icons.menus[1].byKeyboard)
        const under = tile("Lista.txt")
        compare(icons.menus[1].y, under.mapToItem(null, 0, under.height).y)
    }

    function test_nameIsWritten() {
        open("Lista.txt")
        click("Lista.txt")
        keyClick(Qt.Key_F2)
        tryVerify(() => reader.read(focused()).role === "EditableText")
        // Without the end of the name, which tells the type.
        compare(focused().selectedText, "Lista")
        disk.type("Compras de sábado")
        keyClick(Qt.Key_Return)
        tryVerify(() => disk.has(`${mesa}/Compras de sábado.txt`))
        tryVerify(() => tiles().some(one => one.name === "Compras de sábado.txt"))
        // In the same place, although it comes earlier now.
        compare(cells()["Compras de sábado.txt"], "0,2")
        // Somewhere else it is given up.
        click("Comece aqui.txt")
        keyClick(Qt.Key_F2)
        tryVerify(() => reader.read(focused()).role === "EditableText")
        disk.type("outro")
        keyClick(Qt.Key_Escape)
        verify(disk.has(`${mesa}/Comece aqui.txt`))
        verify(focused() !== null)
        keyClick(Qt.Key_Up)
        compare(selected(), ["Projetos"])
    }

    function test_pointer() {
        open("a.txt", "b.txt")
        click("a.txt")
        compare(selected(), ["a.txt"])
        click("b.txt", Qt.LeftButton, Qt.ControlModifier)
        compare(selected().sort(), ["a.txt", "b.txt"])
        click("a.txt", Qt.RightButton)
        compare(icons.menus[0].names.sort(), ["a.txt", "b.txt"])
        mouseClick(icons, 700, 500, Qt.RightButton)
        compare(icons.menus[1].names, [])
        compare([icons.menus[1].x, icons.menus[1].y], [700, 500])
        compare(selected(), [])
        // Around some of them.
        mousePress(icons, 400, 150)
        mouseMove(icons, 200, 200)
        mouseMove(icons, 30, 330)
        const marked = descendants(icons, item => item instanceof Marquee)
        compare(marked.length, 1)
        compare(place(marked[0], icons), [30, 150, 370, 180])
        compare(selected().sort(), ["a.txt", "b.txt"])
        mouseRelease(icons, 30, 330)
        compare(descendants(icons, item => item instanceof Marquee).length, 0)
        compare(selected().length, 2)
        mouseClick(icons, 700, 500)
        compare(selected(), [])
        const opened = spyOn(icons, "opened")
        const one = tile("a.txt")
        // Nobody opens a text in this home, and that has an answer.
        const said = spyOn(works.chosen, "renewed")
        mouseDoubleClickSequence(one, one.width / 2, 30)
        compare(opened.signalArguments[0][0].map(entry => entry.name), ["a.txt"])
        tryCompare(said, "count", 1)
        works.chosen.refused()
    }

    // R3 and R4: what is made or put here gets a place, and nothing else moves.
    function test_newOnes() {
        open("a.txt", "c.txt")
        const menu = lists.ofBackground(null)
        choose(menu, "Nova pasta")
        tryVerify(() => reader.read(focused())?.role === "EditableText")
        compare(focused().selectedText, "Nova pasta")
        disk.type("Beta")
        keyClick(Qt.Key_Return)
        tryVerify(() => disk.has(`${mesa}/Beta`))
        tryVerify(() => cells()["Beta"] !== undefined)
        compare(cells(), { "Projetos": "0,0", "a.txt": "0,1", "c.txt": "0,2", "Comece aqui.txt": "0,3", "Beta": "0,4" })
        choose(menu, "Novo documento de texto")
        tryVerify(() => reader.read(focused())?.role === "EditableText")
        compare(focused().selectedText, "Novo documento")
        keyClick(Qt.Key_Escape)
        verify(disk.has(`${mesa}/Novo documento.txt`))
        // Another program.
        disk.write(`${mesa}/b.txt`, "b")
        tryVerify(() => cells()["b.txt"] !== undefined)
        compare(cells()["b.txt"], "0,6")
        disk.remove(`${mesa}/a.txt`)
        tryVerify(() => cells()["a.txt"] === undefined)
        compare(cells()["c.txt"], "0,2")
        // Copied here from somewhere else, and once more, which is another file.
        FileClipboard.copy([disk.url("Documentos/Lista de compras.txt")])
        for (const name of ["Lista de compras.txt", "Lista de compras 2.txt"]) {
            choose(lists.ofBackground(null), "Colar")
            if (name.includes("2")) {
                tryVerify(() => works.conflict.asks)
                compare(works.conflict.inquiry.decision, "both")
                works.conflict.accepted("")
            }
            tryVerify(() => cells()[name] !== undefined, 5000, `${name} in ${disk.names(mesa)}`)
        }
        verify(disk.has("Documentos/Lista de compras.txt"))
    }

    function test_arranged() {
        open("a.ogg", "b.txt", "c.ogg")
        icons.places.moveBy([url("a.ogg")], Qt.point(4 * icons.cellWidth, 0))
        waitForPolish(suite.Window.window)
        compare(cells()["a.ogg"], "4,1")
        const menu = lists.ofBackground(null)
        choose(menu, "Organizar por nome")
        waitForPolish(suite.Window.window)
        compare(cells(), { "Projetos": "0,0", "a.ogg": "0,1", "b.txt": "0,2", "c.ogg": "0,3", "Comece aqui.txt": "0,4" })
        choose(menu, "Organizar por tipo")
        waitForPolish(suite.Window.window)
        const byType = cells()
        compare(Math.abs(byType["a.ogg"].slice(2) - byType["c.ogg"].slice(2)), 1)
        compare(Math.abs(byType["b.txt"].slice(2) - byType["Comece aqui.txt"].slice(2)), 1)
        // Free of the grid, where the person lets go.
        verify(menu.find(item => item.label === "Alinhar à grade").checked)
        choose(menu, "Alinhar à grade")
        verify(!Desktop.iconsAligned)
        icons.places.moveBy([url("a.ogg")], Qt.point(250, 30))
        waitForPolish(suite.Window.window)
        verify(cells()["a.ogg"].startsWith("2.5,"))
        Desktop.iconsAligned = true
        tryVerify(() => /^[23],\d$/.test(cells()["a.ogg"]))
    }

    // R11: what does not fit is not lost.
    function test_tooMany() {
        icons = make(iconsType, { width: 460, height: 420 })
        for (let i = 0; i < 20; ++i) {
            disk.write(`${mesa}/Texto ${i}.txt`, "")
        }
        settle(22)
        const all = icons.places.columns * icons.places.rows
        verify(all < 22)
        const others = tiles().find(one => one.name.startsWith("Mais "))
        compare(others.name, `Mais ${22 - all + 1} itens`)
        compare(tiles().length, all)
        const wanted = spyOn(icons, "folderWanted")
        mouseClick(others, 40, 30)
        compare(wanted.count, 1)
        const button = descendants(icons, item => item.text === others.name && item.clicked !== undefined)[0]
        compare(reader.read(button).role, "Button")
        button.forceActiveFocus(Qt.TabFocusReason)
        keyClick(Qt.Key_Return)
        compare(wanted.count, 2)
    }

    // R6: the trash, from the desktop to the dock.
    function test_trash() {
        const dock = make(dockType)
        const trash = dock.items()[dock.items().length - 1]
        tryCompare(TrashCan, "count", 1)
        const shown = () => descendants(trash, item => item instanceof AppIcon)[0].name
        compare(trash.text, "Lixeira (1)")
        compare(reader.read(trash).name, "Lixeira")
        compare(reader.read(trash).description, "1 item")
        compare(shown(), "trash-full")
        open("a.txt", "b.txt")
        click("a.txt")
        keyClick(Qt.Key_Delete)
        tryVerify(() => !disk.has(`${mesa}/a.txt`))
        tryCompare(TrashCan, "count", 2)
        compare(trash.text, "Lixeira (2)")
        click("b.txt")
        keyClick(Qt.Key_Backspace)
        tryCompare(TrashCan, "count", 3)
        const wanted = spyOn(dock, "trashRequested")
        const menus = spyOn(dock, "trashMenuRequested")
        // The dock is alone in its window.
        icons.visible = false
        dock.focusFirst()
        keyClick(Qt.Key_Left)
        compare(reader.read(focused()).name, "Lixeira")
        keyClick(Qt.Key_Return)
        compare(wanted.count, 1)
        keyClick(Qt.Key_Menu)
        compare(menus.count, 1)
        mouseClick(trash, 20, 20, Qt.RightButton)
        compare(menus.count, 2)
        const menu = works.ofTrash(null)
        compare(labels(menu), ["Abrir", "Abrir em nova janela", "-", "Esvaziar lixeira"])
        choose(menu, "Esvaziar lixeira")
        verify(works.asked.asks)
        verify(works.asked.danger)
        const question = make(questionType, { question: works.asked })
        question.begin()
        compare(focused().text, "Cancelar")
        keyClick(Qt.Key_Return)
        verify(!works.asked.asks)
        compare(TrashCan.count, 3)
        choose(works.ofTrash(null), "Esvaziar lixeira")
        works.asked.accepted("")
        tryCompare(TrashCan, "count", 0)
        compare(trash.text, "Lixeira")
        compare(shown(), "trash")
        verify(works.ofTrash(null).find(item => item.label === "Esvaziar lixeira").disabled)
        icons.visible = true
        // For good, and only after a yes.
        disk.write(`${mesa}/a.txt`, "a")
        tryVerify(() => tiles().some(one => one.name === "a.txt"))
        click("a.txt")
        keyClick(Qt.Key_Delete, Qt.ShiftModifier)
        verify(works.asked.asks)
        verify(disk.has(`${mesa}/a.txt`))
        works.asked.accepted("")
        tryVerify(() => !disk.has(`${mesa}/a.txt`))
        wait(50)
        compare(TrashCan.count, 0)
        disk.trashAgain()
        tryCompare(TrashCan, "count", 1)
    }

    // R4: as in the window of the files, in the dialog of the shell.
    function test_questions() {
        open("a.txt")
        disk.write(`${mesa}/Projetos/a.txt`, "another")
        const question = make(questionType, { question: works.conflict })
        Errands.put([url("a.txt")], url("Projetos"), Qt.CopyAction)
        tryVerify(() => works.conflict.asks)
        question.begin()
        waitForPolish(suite.Window.window)
        verify(works.conflict.title.includes("a.txt"))
        compare(descendants(question, item => item instanceof SegmentedControl).length, 1)
        keyClick(Qt.Key_Escape)
        tryVerify(() => !works.conflict.asks)
        compare(disk.read(`${mesa}/Projetos/a.txt`), "another")
        disk.remove(`${mesa}/Projetos/a.txt`)
        // The properties are only read.
        click("a.txt")
        keyClick(Qt.Key_Return, Qt.AltModifier)
        verify(works.facts.asks)
        const facts = make(questionType, { question: works.facts })
        facts.begin()
        waitForPolish(suite.Window.window)
        compare(works.facts.title, "a.txt")
        verify(works.facts.facts.length > 2)
        compare(descendants(facts, item => item instanceof FactsPicture).length, 1)
        compare(focused().text, "Fechar")
        keyClick(Qt.Key_Return)
        verify(!works.facts.asks)
    }

    // R8: the menus of the prototype, in its order.
    function test_menus() {
        open("a.txt")
        compare(labels(lists.ofBackground(null)), ["Nova pasta", "Novo documento de texto", "Colar", "-", "Organizar por nome", "Organizar por tipo",
            "Alinhar à grade", "-", "Mostrar relógio", "Mostrar agenda", "Mostrar desempenho", "-", "Estilo da área de trabalho…",
            "Papel de parede…", "Nova área de trabalho"])
        verify(lists.ofBackground(null).find(item => item.label === "Colar").disabled)
        compare(labels(lists.ofBar("go", null)), ["Início", "Área de trabalho", "Documentos", "Downloads", "Imagens", "Vídeos", "Música", "Lixeira"])
        compare(labels(lists.ofBar("system", null)), ["Sobre o Orla", "Configurações…", "-", "Menu de aplicativos", "Visão geral", "-", "Ajuda"])
        const help = lists.ofBar("system", null).pop().items
        compare(labels(help), ["Apresentação do Orla", "Atalhos de teclado", "Guia do Orla"])
        const welcomed = spyOn(lists, "welcomeRequested")
        help[0].run()
        compare(welcomed.count, 1)
        // What this computer cannot do is not there, but anybody may leave.
        const session = labels(lists.ofBar("session", null))
        verify(session.some(label => label.startsWith("Sair de ")), session)
        compare(labels(lists.ofBar("application", null)), ["Nova pasta", "Novo documento de texto", "-", "Papel de parede…"])
        // Without the icons there is nothing to arrange, and the new ones still have a folder.
        works.icons = null
        const menu = lists.ofBackground(null)
        for (const label of ["Organizar por nome", "Organizar por tipo"]) {
            verify(menu.find(item => item.label === label).disabled)
        }
        const said = spyOn(works, "message")
        choose(menu, "Nova pasta")
        tryCompare(said, "count", 1)
        compare(said.signalArguments[0][0], "Nova pasta está na área de trabalho")
        verify(disk.has(`${mesa}/Nova pasta`))
        // The menu of the files of the window, with what the desktop can do.
        works.icons = icons
        click("a.txt")
        const own = labels(works.ofEntries(icons.selection, null))
        for (const label of ["Abrir", "Abrir com…", "Recortar", "Copiar", "Duplicar", "Renomear", "Mover para a lixeira", "Propriedades"]) {
            verify(own.includes(label), `${label} in ${own}`)
        }
    }

    // R7: the launcher finds files, after the applications.
    function test_launcher() {
        disk.write("Documentos/Relatório de marés.txt", "")
        const launcher = make(launcherType)
        const opened = spyOn(launcher, "opened")
        const files = spyOn(launcher, "fileOpened")
        const menus = spyOn(launcher, "fileMenuRequested")
        const rows = () => descendants(launcher, item => item instanceof LauncherFile)
        const headings = () => descendants(launcher, item => reader.read(item).role === "Heading").map(item => item.text)
        launcher.reset()
        compare(reader.read(focused()).name, "Procurar aplicativos e arquivos")
        compare(rows(), [])
        keyClick("a")
        tryVerify(() => rows().length === 7 && !launcher.looking)
        waitForPolish(suite.Window.window)
        compare(headings(), ["Aplicativos", "Arquivos"])
        // Beside of the prototype. The dialog grows around its middle there.
        const wanted = prototypeShell.found
        const [left, top] = wanted.launcher[0]
        const here = one => { const at = place(one, launcher); return [at[0] + left, at[1] + top, at[2], at[3]] }
        rows().forEach((one, i) => check(here(one), wanted.found[i], `file ${i}`))
        compare(different.join("\n"), "")
        // An application comes first.
        verify(!rows()[0].first)
        keyClick(Qt.Key_Return)
        compare(opened.count, 1)
        // Without accents and without capitals, and then the file does.
        launcher.reset()
        disk.type("relatorio")
        tryVerify(() => rows().length === 1)
        compare(headings(), ["Arquivos"])
        verify(rows()[0].first)
        compare(rows()[0].text, "Relatório de marés.txt")
        compare(reader.read(rows()[0]).description, "~/Documentos")
        keyClick(Qt.Key_Return)
        compare(files.signalArguments[0][0].name, "Relatório de marés.txt")
        keyClick(Qt.Key_Down)
        compare(reader.read(focused()).name, "Relatório de marés.txt")
        keyClick(Qt.Key_Return)
        compare(files.count, 2)
        keyClick(Qt.Key_Menu)
        compare(menus.count, 1)
        mouseClick(rows()[0], 200, 20, Qt.RightButton)
        compare(menus.count, 2)
        compare(labels(works.ofFound(rows()[0].entry, null, () => {})), ["Abrir", "Abrir com…", "Mostrar na pasta", "-", "Propriedades"])
        keyClick(Qt.Key_Up)
        verify(reader.read(focused()).role === "EditableText")
        disk.type("zzz")
        tryVerify(() => descendants(launcher, item => reader.read(item).role === "AlertMessage").length === 1)
        disk.remove("Documentos/Relatório de marés.txt")
    }

    // R9: a long work says how far it is and can be ended.
    function test_longWork() {
        const meter = make(meterType, { symbol: "folder", text: "Copiando…", value: 40, unit: "%", stop: "Cancelar" })
        compare(reader.read(meter).name, "Copiando…, 40%")
        const button = descendants(meter, item => item instanceof IconButton)[0]
        compare(reader.read(button).name, "Cancelar")
        const stopped = spyOn(meter, "stopped")
        mouseClick(button)
        compare(stopped.count, 1)
        const texts = descendants(meter, item => item instanceof Label)
        compare(texts.map(one => one.text), ["Copiando…", "40%"])
        verify(place(texts[1], meter)[0] + texts[1].width <= place(button, meter)[0])
        texts.forEach(one => verify(!one.truncated))
    }

    // With every size of text and of icon, no name is over the next icon.
    function test_textFits_data() {
        const rows = []
        for (const scale of [85, 100, 135]) {
            for (const size of ["s", "m", "l"]) {
                rows.push({ tag: `${size} ${scale}`, scale: scale, size: size })
            }
        }
        return rows
    }
    function test_textFits(data) {
        Theme.textScale = data.scale
        Desktop.iconSize = data.size
        open("Fotos da viagem de outubro de 2026 para o litoral.txt", "Um nome bem comprido de um arquivo qualquer.txt", "c.txt")
        const all = tiles()
        for (const one of all) {
            const label = descendants(one, item => item instanceof Label)[0]
            const at = label.mapToItem(one, 0, 0)
            verify(at.y + label.height <= one.height, `"${one.name}" goes out of its place: ${at.y + label.height} and ${one.height}`)
            verify(at.x >= 0 && at.x + label.width <= one.width)
            const place = one.mapToItem(icons, 0, 0)
            for (const other of all) {
                const next = other.mapToItem(icons, 0, 0)
                verify(other === one || next.x >= place.x + one.width || place.x >= next.x + other.width
                    || next.y >= place.y + one.height || place.y >= next.y + other.height, `"${one.name}" is over "${other.name}"`)
            }
        }
    }
}
