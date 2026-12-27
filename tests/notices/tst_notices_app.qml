import QtQuick
import QtQuick.Templates as T
import QtTest
import Orla
import Orla.App
import Orla.Notices
import Orla.NoticesApp
import Orla.Services
import Orla.Settings

// Spec 0028: the window of the notices, with the real server and commands of the shell at the other side of the bus.
TestCase {
    id: suite

    property var app: null
    property list<string> different: []

    name: "NoticesApp"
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
        failOnWarning(/.?/)
        Theme.motionRequested = false
        different = []
        app.width = 560 - 2 * Theme.frameSide
        app.height = 580 - Theme.frameTop - Theme.frameSide
        NoticePreferences.quiet = false
        for (const sender of NoticePreferences.muted) {
            NoticePreferences.setMuted(sender, false)
        }
        begin("{}")
        app.requestActivate()
    }
    function cleanup() {
        Appearance.textScale = 100
        while (menuLines().length > 0) {
            keyClick(Qt.Key_Escape)
            wait(20)
        }
        mouseMove(app.contentItem, 1, 1)
    }

    // Another shell, with these notices from before.
    function begin(history) {
        shell.stop()
        tryCompare(NoticeBook, "available", false)
        shell.start(history)
        tryCompare(NoticeBook, "available", true)
        compare(NoticeBook.count, shell.count)
        settle()
    }
    function settle() {
        waitForPolish(app)
        wait(0)
        waitForPolish(app)
    }
    // Sends these, one after the other, and waits until the window has them.
    function receive(sender, titles, about = {}) {
        const before = NoticeBook.count
        for (const title of titles) {
            shell.send(sender, title, `Texto de ${title}`, about)
        }
        tryCompare(NoticeBook, "count", before + titles.length)
        settle()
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
    function named(name) {
        const [found] = descendants(app.contentItem, child => reader.read(child).name === name && !child.Accessible.ignored)
        verify(found, `there is no "${name}"`)
        return found
    }
    function titles() {
        return all(NoticeRow).map(row => row.entry.title)
    }
    function outline() {
        return descendants(app.contentItem, child => {
            const read = reader.read(child)
            return read.name && !read.invisible && read.role !== "Client" && !child.Accessible.ignored
        }).map(child => reader.read(child)).map(read => `${read.role}: ${read.name}`)
    }
    function focused() {
        const item = app.activeFocusItem
        verify(item?.visualFocus, "the focus is not visible")
        return reader.read(item).name
    }
    // By the keyboard, also when it already had the focus from the pointer.
    function focusOn(name) {
        app.contentItem.forceActiveFocus()
        named(name === "Preferências" ? "Não perturbe" : "Preferências").forceActiveFocus()
        named(name).forceActiveFocus(Qt.TabFocusReason)
    }
    // Those of the menu that is open, and one of them.
    function menuLines() {
        const [menu] = descendants(app.contentItem.T.Overlay.overlay, item => item instanceof MenuContent)
        return menu ? descendants(menu, item => item instanceof MenuItemButton) : []
    }
    function chooseInMenu(text) {
        tryVerify(() => menuLines().length > 0)
        const [line] = menuLines().filter(item => reader.read(item).name === text)
        verify(line, `no "${text}" among ${menuLines().map(item => reader.read(item).name)}`)
        mouseClick(line)
        tryVerify(() => menuLines().length === 0)
    }

    // From the corner of the window, as the prototype was measured.
    function place(item) {
        const at = item.mapToItem(app.contentItem, 0, 0)
        return [at.x + Theme.frameSide, at.y + Theme.frameTop, item.width, item.height]
    }
    function check(found, wanted, what, parts = [0, 1, 2, 3]) {
        if (!wanted || parts.some(part => Math.abs(found[part] - wanted[part]) > 1)) {
            different.push(`${what}: ${found.map(one => one.toFixed(2))} and not ${wanted}`)
        }
    }
    // Of a text, only where it is drawn, and its middle.
    function checkText(container, text, wanted, what) {
        const [label] = descendants(container, item => item instanceof Label && item.text === text)
        verify(label, `no text "${text}"`)
        const at = place(label)
        const free = label.horizontalAlignment === Text.AlignHCenter ? (label.width - label.drawnWidth) / 2 : 0
        check([at[0] + free, at[1] + at[3] / 2, label.drawnWidth], [wanted[0], wanted[1] + wanted[3] / 2, wanted[2]], what, [0, 1, 2])
    }

    // R1.
    function test_measures_data() {
        return ["list", "filters", "empty", "quiet"].map(tag => ({ tag: tag }))
    }
    function test_measures({ tag }) {
        const wanted = prototype[tag]
        // The names of the applications of the prototype.
        const senders = tag === "filters" ? ["Avisos", "Arquivos", "Calendário", "Avisos"] : []
        NoticePreferences.quiet = tag === "quiet"
        begin(wanted.rows.length > 0 ? shell.history(senders) : "{}")
        const [list] = all(NoticeRows)
        list.now = new Date("2026-12-22T12:41:00Z")
        settle()
        const page = app.contentItem
        checkText(page, wanted.rows.length > 0 ? "2 avisos novos" : "Avisos", wanted.title, "title")
        const tools = all(IconButton).slice(0, 3)
        tools.forEach((tool, i) => check(place(tool), wanted.tools[i], tool.text))
        const [filters] = all(NoticeFilters)
        const chosen = filters ? descendants(filters, item => item instanceof Button) : []
        compare(chosen.map(item => item.text), wanted.filters.map(one => one[0]))
        chosen.forEach((item, i) => {
            check(place(item), wanted.filters[i][1], item.text)
            checkText(item, item.text, wanted.filters[i][2], `text ${item.text}`)
        })
        const [sheet] = all(ContentSheet)
        check(place(sheet), wanted.sheet, "sheet")
        for (const [text, at] of wanted.captions) {
            checkText(sheet, text, at, text)
        }
        const rows = all(NoticeRow)
        compare(rows.length, wanted.rows.length)
        rows.forEach((row, i) => {
            const one = wanted.rows[i]
            check(place(row), one.place, `row ${i}`)
            check(place(descendants(row, item => item instanceof NoticeIcon)[0]), one.picture, `picture ${i}`)
            checkText(row, row.entry.title, one.title, `title ${i}`)
            checkText(row, row.ago, one.time, `time ${i}`)
            // Of a body in several lines the width is of the longest one.
            checkText(row, row.entry.body, one.body, `body ${i}`)
            check(place(descendants(row, item => item instanceof IconButton)[0]), one.remove, `remove ${i}`)
        })
        if (wanted.empty.length > 0) {
            checkText(sheet, "Tudo em dia", wanted.empty[0], "empty")
            checkText(sheet, tag === "quiet" ? "O modo Não perturbe está ligado." : "Quando algo acontecer, aparece aqui.", wanted.empty[1], "empty note")
        }
        for (const [text, at, inside] of wanted.foot) {
            const button = named(text)
            check(place(button), at, text)
            checkText(button, text, inside, `text ${text}`)
        }
        compare(different.join("\n"), "")
    }

    // R2 and R9.
    function test_isRead() {
        receive("Correio", ["Primeiro"])
        receive("Barco", ["Segundo"], { actions: ["now", "Içar a vela"] })
        const lines = outline()
        compare(lines, ["Heading: 2 avisos novos", "Button: Não perturbe", "Button: Marcar tudo como lido", "Button: Limpar avisos",
            "Grouping: Aplicativos", "Button: Todos", "Button: Barco", "Button: Correio",
            "Grouping: Avisos", "Heading: Hoje",
            "ListItem: Barco. Segundo. Texto de Segundo. agora", "Button: Abrir Segundo", "Button: Içar a vela", "Button: Remover Segundo",
            "ListItem: Correio. Primeiro. Texto de Primeiro. agora", "Button: Abrir Primeiro", "Button: Remover Primeiro",
            "Button: Enviar aviso de teste", "Button: Preferências"])
        compare(reader.read(all(NoticeRow)[0]).description, "Não lido")
        compare(["Todos", "Barco"].map(name => reader.read(named(name))).map(read => [read.checkable, read.checked]), [[true, true], [true, false]])
    }

    // R2, R3 and R5: what a click does is done by the shell, and what changes there is seen here.
    function test_opensAndAnswers() {
        receive("Correio", ["Um"])
        receive("Barco", ["Dois"], { actions: ["now", "Içar a vela"] })
        mouseClick(named("Abrir Um"))
        tryCompare(shell, "told", ["open Um"])
        tryCompare(NoticeBook, "unread", 1)
        mouseClick(named("Içar a vela"))
        tryCompare(shell, "told", ["open Um", "choose now Dois"])
        tryCompare(NoticeBook, "unread", 0)
        // Its program was told, and has nothing more to do.
        tryVerify(() => descendants(app.contentItem, item => item instanceof NoticeButtons).length === 0)
        verify(outline().includes("Heading: Avisos"))
    }

    // R4.
    function test_filters() {
        receive("Correio", ["Um", "Dois"])
        compare(all(NoticeFilters).length, 0)
        receive("Barco", ["Três"])
        compare(all(NoticeFilters).length, 1)
        compare(titles(), ["Três", "Dois", "Um"])
        mouseClick(named("Correio"))
        settle()
        compare(titles(), ["Dois", "Um"])
        // The title goes on counting all of them.
        verify(outline().includes("Heading: 3 avisos novos"))
        // A new one of another application does not come among them.
        receive("Barco", ["Quatro"])
        compare(titles(), ["Dois", "Um"])
        compare(descendants(all(NoticeFilters)[0], item => item instanceof Button).map(item => item.text), ["Todos", "Barco", "Correio"])
        mouseClick(named("Remover Dois"))
        tryVerify(() => titles().length === 1)
        compare(NoticeBook.chosen, "name:Correio")
        mouseClick(named("Remover Um"))
        // The last one of it: all of the others are back.
        tryVerify(() => titles().length === 2)
        compare(NoticeBook.chosen, "")
        compare(all(NoticeFilters).length, 0)
    }
    function test_manyFilters() {
        for (let i = 0; i < 12; ++i) {
            receive(`Programa número ${i}`, [`Aviso ${i}`])
        }
        const [filters] = all(NoticeFilters)
        focusOn("Todos")
        for (let i = 11; i >= 0; --i) {
            keyClick(Qt.Key_Tab)
            compare(focused(), `Programa número ${i}`)
            const at = app.activeFocusItem.mapToItem(filters, 0, 0).x
            verify(at >= 0 && at + app.activeFocusItem.width <= filters.width, `${focused()} is out of sight`)
        }
        keyClick(Qt.Key_Space)
        compare(titles(), ["Aviso 0"])
        // Nobody can write a name that takes more than the window.
        receive("Um nome que não termina nunca ".repeat(5), ["Comprido"])
        const [button] = descendants(filters, item => item instanceof Button).filter(item => item.text.startsWith("Um nome"))
        verify(button.width <= filters.width)
    }

    // R5.
    function test_menu() {
        receive("Correio", ["Um", "Dois"])
        const [row] = all(NoticeRow)
        mouseClick(row, 100, 20, Qt.RightButton)
        tryVerify(() => menuLines().length > 0)
        compare(menuLines().map(item => reader.read(item).name), ["Abrir", "Marcar como lido", "Silenciar Correio", "Remover"])
        chooseInMenu("Marcar como lido")
        tryCompare(NoticeBook, "unread", 1)
        compare(shell.unread, 1)
        mouseClick(all(NoticeRow)[0], 100, 20, Qt.RightButton)
        chooseInMenu("Marcar como não lido")
        tryCompare(NoticeBook, "unread", 2)
        mouseClick(all(NoticeRow)[0], 100, 20, Qt.RightButton)
        chooseInMenu("Silenciar Correio")
        verify(NoticePreferences.isMuted("name:Correio"))
        // From the keyboard, which comes back to the list.
        focusOn("Abrir Dois")
        keyClick(Qt.Key_Menu)
        tryVerify(() => menuLines().length > 0)
        keyClick(Qt.Key_Escape)
        tryVerify(() => menuLines().length === 0)
        compare(focused(), "Abrir Dois")
        keyClick(Qt.Key_Menu)
        tryVerify(() => menuLines().length > 0)
        keyClick(Qt.Key_End)
        keyClick(Qt.Key_Return)
        tryCompare(NoticeBook, "count", 1)
        settle()
        compare(focused(), "Abrir Um")
    }
    function test_allOfThem() {
        receive("Correio", ["Um", "Dois"])
        receive("Barco", ["Três"])
        // Also those that are not shown.
        mouseClick(named("Barco"))
        mouseClick(named("Marcar tudo como lido"))
        tryCompare(NoticeBook, "unread", 0)
        focusOn("Limpar avisos")
        keyClick(Qt.Key_Space)
        tryCompare(NoticeBook, "count", 0)
        compare(shell.count, 0)
        compare(focused(), "Não perturbe")
        settle()
        verify(outline().includes("StaticText: Tudo em dia"))
        verify(reader.read(named("Limpar avisos")).disabled)
    }

    // R6, in the window. How it arrives is in tests/shell/test_notices_app.py.
    function test_sendsATest() {
        mouseClick(named("Enviar aviso de teste"))
        tryCompare(NoticeBook, "count", 1)
        settle()
        compare(all(NoticeRow).map(row => [row.entry.name, row.entry.title, row.entry.body, row.entry.icon, row.entry.ownIcon]),
            [["Avisos", "Aviso de teste", "É assim que os avisos chegam na tela.", "notices", true]])
        mouseClick(named("Não perturbe"))
        verify(NoticePreferences.quiet)
        verify(reader.read(named("Não perturbe")).checked)
        mouseClick(named("Enviar aviso de teste"))
        tryVerify(() => all(NoticeRow)[0]?.entry.body === "Chegou em silêncio, porque o modo Não perturbe está ligado.")
        // It takes the place of the one before.
        compare(NoticeBook.count, 1)
    }
    function test_preferences() {
        mouseClick(named("Preferências"))
        tryCompare(shell, "told", ["settings notif"])
    }

    // R7.
    function test_withoutShell() {
        receive("Correio", ["Um"])
        shell.stop()
        tryCompare(NoticeBook, "available", false)
        settle()
        compare(titles(), [])
        const lines = outline()
        verify(lines.includes("StaticText: Avisos indisponíveis"), lines)
        verify(lines.includes("StaticText: A sessão do Orla não responde. Os avisos voltam junto com ela."), lines)
        verify(reader.read(named("Enviar aviso de teste")).disabled)
        mouseClick(named("Preferências"))
        tryVerify(() => all(AppMessage).length === 1)
        verify(descendants(app.contentItem, item => item instanceof Label).some(label => label.text === "A sessão do Orla não respondeu"))
        // It comes back on its own.
        shell.start(shell.history([]))
        tryCompare(NoticeBook, "count", 4)
        settle()
        compare(titles().length, 4)
    }

    function test_keyboard() {
        receive("Correio", ["Um", "Dois", "Três", "Quatro"])
        focusOn("Não perturbe")
        const stops = [focused()]
        for (let i = 0; i < 4; ++i) {
            keyClick(Qt.Key_Tab)
            stops.push(focused())
        }
        compare(stops, ["Não perturbe", "Marcar tudo como lido", "Limpar avisos", "Abrir Quatro", "Remover Quatro"])
        const go = (key, name) => {
            keyClick(key)
            compare(focused(), name)
        }
        go(Qt.Key_Down, "Abrir Três")
        go(Qt.Key_End, "Abrir Um")
        go(Qt.Key_Down, "Abrir Um")
        go(Qt.Key_Up, "Abrir Dois")
        go(Qt.Key_Home, "Abrir Quatro")
        go(Qt.Key_Up, "Abrir Quatro")
        keyClick(Qt.Key_Delete)
        tryCompare(NoticeBook, "count", 3)
        settle()
        compare(focused(), "Abrir Três")
        // With the pointer, the next one is ready for the keyboard, without a ring that nobody asked for.
        mouseClick(named("Remover Dois"))
        tryCompare(NoticeBook, "count", 2)
        settle()
        compare(reader.read(app.activeFocusItem).name, "Abrir Um")
        verify(!app.activeFocusItem.visualFocus)
        keyClick(Qt.Key_Delete)
        tryCompare(NoticeBook, "count", 1)
        keyClick(Qt.Key_Delete)
        tryCompare(NoticeBook, "count", 0)
        settle()
        compare(reader.read(app.activeFocusItem).name, "Não perturbe")
    }

    function test_pictures() {
        receive("Correio", ["Foto"], { picture: "#ff0000" })
        const [icon] = all(NoticeIcon)
        tryCompare(icon, "pictured", true)
        let picture = null
        icon.grabToImage(result => picture = result)
        tryVerify(() => picture !== null)
        receive("Barco", ["Sem foto"])
        verify(!all(NoticeIcon)[0].pictured)
    }

    // R9: in the smallest window, with the largest letters.
    function test_sizes_data() {
        const all = []
        for (const scale of [85, 100, 135]) {
            for (const [width, height] of [[360, 340], [560, 580], [1200, 900]]) {
                all.push({ tag: `${width}x${height} ${scale}%`, width: width, height: height, scale: scale })
            }
        }
        return all
    }
    function test_sizes({ width, height, scale }) {
        Appearance.textScale = scale
        app.width = width - 2 * Theme.frameSide
        app.height = height - Theme.frameTop - Theme.frameSide
        begin(shell.history(["Avisos", "Arquivos", "Calendário", "Programa com um nome comprido"]))
        const page = app.contentItem
        const inside = item => {
            const at = item.mapToItem(page, 0, 0)
            return at.x >= -.5 && at.x + item.width <= page.width + .5
        }
        for (const item of [...all(IconButton), ...all(NoticeRow), ...all(ContentSheet), named("Enviar aviso de teste"), named("Preferências")]) {
            verify(inside(item), reader.read(item).name)
        }
        for (const row of all(NoticeRow)) {
            for (const label of descendants(row, item => item instanceof Label)) {
                const at = label.mapToItem(row, 0, 0)
                verify(at.y >= 0 && at.y + label.height <= row.height + 1, `"${label.text}" leaves its notice`)
                verify(at.x + label.drawnWidth <= row.width, `"${label.text}" leaves its notice`)
            }
        }
        // The buttons at the bottom are always there.
        const foot = named("Preferências")
        verify(foot.mapToItem(page, 0, 0).y + foot.height <= page.height)
        verify(all(ContentSheet)[0].height > 60, "there is no room for the list")
    }
}
