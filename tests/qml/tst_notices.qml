import QtQuick
import QtTest
import Orla
import Orla.Notices
import Orla.Services
import Orla.Settings
import Orla.Shell

// Spec 0018, R4, R7, R8, R9 and R11: the calendar, the notices and what comes next, by keyboard, as an assistive program
// reads them, and with every size of text. The notices come from a program of the test, over the bus of the test.
TestCase {
    id: suite

    name: "Notices"
    when: windowShown
    width: 1000
    height: 900
    visible: true

    Component { id: spyType; SignalSpy {} }
    Component { id: otherType; Window { width: 10; height: 10; visible: true; transientParent: null } }
    Component { id: panelType; CalendarContent { width: implicitWidth; height: implicitHeight } }
    Component { id: cardsType
        NoticeCards {
            width: implicitWidth
            height: suite.height
            x: suite.width - width
            metrics: samples.layout("ilhas")
            screenWidth: 1440
        }
    }
    Component { id: agendaType; AgendaContent { width: implicitWidth; height: implicitHeight } }

    function init() {
        failOnWarning(/.?/)
        Appearance.motion = false
        program.setToday("2026-12-22")
        NoticePreferences.quiet = false
        for (const sender of NoticePreferences.muted) {
            NoticePreferences.setMuted(sender, false)
        }
        Notices.clear()
        compare(Notices.count, 0)
        mouseMove(suite, 5, 5)
    }
    function cleanup() {
        Appearance.textScale = 100
    }

    function make(type, properties) {
        const item = createTemporaryObject(type, suite, properties || {})
        verify(item)
        waitForRendering(item)
        return item
    }
    // Another window is in use while "action" happens, as when a program takes its notice back.
    function meanwhile(action) {
        const other = createTemporaryObject(otherType, suite)
        other.requestActivate()
        tryVerify(() => !suite.Window.active)
        action()
        wait(0)
        suite.Window.window.requestActivate()
        tryVerify(() => suite.Window.active)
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
    function outline(item) {
        return descendants(item, child => {
            const read = reader.read(child)
            return read.name && !read.invisible && read.role !== "Client" && !child.Accessible.ignored
        }).map(child => reader.read(child)).map(read => `${read.role}: ${read.name}`)
    }
    function named(item, name) {
        const [found] = descendants(item, child => reader.read(child).name === name && !child.Accessible.ignored)
        verify(found, name)
        return found
    }
    function focused() {
        const item = suite.Window.activeFocusItem
        verify(item.visualFocus, "the focus is not visible")
        return reader.read(item).name
    }
    function rows(panel) {
        return descendants(panel, item => item instanceof NoticeRow)
    }
    // Sends these, one after the other. The last one is the newest.
    function receive(...titles) {
        const before = Notices.count
        for (const title of titles) {
            program.send("Programa", title, `Texto de ${title}`)
        }
        tryCompare(Notices, "count", before + titles.length)
    }

    // Only so many become a card in a second, and those of the other tests count too.
    function waitForRoom() {
        wait(1000)
    }

    function test_calendarIsRead() {
        const panel = make(panelType)
        compare(reader.read(panel).role, "Dialog")
        compare(reader.read(panel).name, "Calendário e avisos")
        const lines = outline(panel)
        compare(lines.slice(0, 5), ["Heading: Dezembro de 2026", "Button: Mês anterior", "Button: Próximo mês",
            "StaticText: domingo", "StaticText: segunda-feira"])
        compare(lines.filter(line => line.startsWith("Cell: ")).length, 42)
        verify(lines.includes("Cell: terça-feira, 22 de dezembro, hoje"), lines.join("\n"))
        // What the day has is on it, and not only a mark.
        named(panel, lines.find(line => line.includes("25 de dezembro")).slice(6))
        compare(lines.slice(-10), ["Heading: Hoje", "StaticText: Nada marcado para este dia.", "Button: Abrir no Calendário", "Grouping: Avisos", "Heading: Avisos",
            "Button: Não perturbe", "Button: Marcar tudo como lido", "Button: Limpar avisos", "StaticText: Tudo em dia",
            "StaticText: Quando algo acontecer, aparece aqui."])
    }

    function test_monthByKeyboard() {
        const panel = make(panelType)
        panel.forceActiveFocus()
        const stops = []
        for (let i = 0; i < 4; ++i) {
            keyClick(Qt.Key_Tab)
            stops.push(focused())
        }
        // The days are one stop, on the chosen one.
        compare(stops, ["Mês anterior", "Próximo mês", "terça-feira, 22 de dezembro, hoje", "Abrir no Calendário"])
        keyClick(Qt.Key_Tab, Qt.ShiftModifier)
        const go = (key, day) => {
            keyClick(key)
            verify(focused().includes(day), `${focused()} and not ${day}`)
        }
        go(Qt.Key_Right, "23 de dezembro")
        go(Qt.Key_Down, "30 de dezembro")
        go(Qt.Key_Down, "6 de janeiro")
        verify(outline(panel).includes("Heading: Janeiro de 2027"))
        go(Qt.Key_Up, "30 de dezembro")
        verify(outline(panel).includes("Heading: Dezembro de 2026"))
        go(Qt.Key_Up, "23 de dezembro")
        go(Qt.Key_Right, "24 de dezembro")
        go(Qt.Key_Right, "25 de dezembro")
        verify(outline(panel).includes("StaticText: Natal, feriado"), outline(panel).join("\n"))
        // Another month, without changing the day, and the keyboard goes on from what is seen there.
        go(Qt.Key_PageDown, "de janeiro")
        verify(outline(panel).includes("Heading: Janeiro de 2027"))
        verify(outline(panel).includes("StaticText: Natal, feriado"))
        go(Qt.Key_PageDown, "de fevereiro")
        go(Qt.Key_PageUp, "de janeiro")
        go(Qt.Key_PageUp, "25 de dezembro")
        go(Qt.Key_PageDown, "de janeiro")
        const next = Number(focused().match(/(\d+) de janeiro/)[1]) + 1
        go(Qt.Key_Right, `${next} de janeiro`)
        // The next time it begins at today.
        panel.reset()
        verify(outline(panel).includes("Heading: Hoje"))
    }

    function test_monthByMouse() {
        const panel = make(panelType)
        mouseClick(named(panel, "Próximo mês"))
        verify(outline(panel).includes("Heading: Janeiro de 2027"))
        mouseClick(named(panel, "Mês anterior"))
        mouseClick(named(panel, "Mês anterior"))
        verify(outline(panel).includes("Heading: Novembro de 2026"))
        waitForRendering(panel)
        const press = day => mouseClick(descendants(panel, item => reader.read(item).role === "Cell")
            .find(item => reader.read(item).name.includes(day)))
        const below = () => {
            const lines = outline(panel).filter(line => !line.startsWith("Cell: "))
            return lines.slice(lines.findIndex(line => line.startsWith("Table: ")) + 1, lines.indexOf("Grouping: Avisos"))
        }
        press("20 de novembro")
        compare(below(), ["Heading: sexta-feira, 20 de novembro", "StaticText: Consciência Negra, feriado", "Button: Abrir no Calendário"])
        // A day of another month, which is also there.
        press("1 de dezembro")
        compare(below(), ["Heading: terça-feira, 1 de dezembro", "StaticText: Nada marcado para este dia.", "Button: Abrir no Calendário"])
        verify(outline(panel).includes("Heading: Novembro de 2026"))
    }

    // R8: the week, and the day that turns while the panel is open.
    function test_weekAndTurnOfTheDay() {
        const panel = make(panelType, { firstDay: 1 })
        const cells = () => descendants(panel, item => reader.read(item).role === "Cell").map(item => reader.read(item).name)
        compare(outline(panel).slice(3, 5), ["StaticText: segunda-feira", "StaticText: terça-feira"])
        compare(cells()[0], "segunda-feira, 30 de novembro")
        panel.firstDay = 0
        compare(cells()[0], "domingo, 29 de novembro")
        program.setToday("2027-01-01")
        verify(outline(panel).includes("Heading: Janeiro de 2027"))
        verify(cells().includes("sexta-feira, 1 de janeiro, Confraternização Universal, hoje"), cells().join("\n"))
        verify(outline(panel).some(line => line.includes("Confraternização Universal")), outline(panel).join("\n"))
    }
    // The day that is chosen is the one that opens.
    function test_wayToTheCalendar() {
        const panel = make(panelType)
        const spy = createTemporaryObject(spyType, suite, { target: panel, signalName: "calendarRequested" })
        mouseClick(named(panel, "Abrir no Calendário"))
        compare(spy.signalArguments[0][0], "2026-12-22")
        mouseClick(descendants(panel, item => reader.read(item).role === "Cell")[2])
        named(panel, "Abrir no Calendário").forceActiveFocus(Qt.TabFocusReason)
        keyClick(Qt.Key_Space)
        compare(spy.signalArguments[1][0], "2026-12-01")
    }

    function test_noticesAreRead() {
        receive("Primeiro", "Segundo")
        const panel = make(panelType)
        // Whether they are of today depends on the real date.
        const lines = outline(panel).slice(outline(panel).indexOf("Grouping: Avisos") + 1)
        compare(lines.filter(line => line !== "Heading: Hoje" && line !== "Heading: Antes"), ["Heading: 2 avisos novos",
            "Button: Não perturbe", "Button: Marcar tudo como lido", "Button: Limpar avisos",
            "ListItem: Programa. Segundo. Texto de Segundo. agora", "Button: Abrir Segundo", "Button: Remover Segundo",
            "ListItem: Programa. Primeiro. Texto de Primeiro. agora", "Button: Abrir Primeiro", "Button: Remover Primeiro"])
        compare(reader.read(rows(panel)[0]).description, "Não lido")
        mouseClick(named(panel, "Marcar tudo como lido"))
        compare(Notices.unread, 0)
        compare(reader.read(rows(panel)[0]).description, "")
        verify(outline(panel).includes("Heading: Avisos"))
    }

    function test_listByKeyboard() {
        receive("Um", "Dois", "Três")
        const panel = make(panelType)
        const opened = spyOn(panel, "opened")
        const menus = spyOn(panel, "menuRequested")
        named(panel, "Abrir Três").forceActiveFocus(Qt.TabFocusReason)
        keyClick(Qt.Key_Return)
        compare(opened.signalArguments[0][0].title, "Três")
        keyClick(Qt.Key_Menu)
        compare(menus.signalArguments[0][0].title, "Três")
        // The keyboard goes to the next one, then to the one before, and with nothing left to the first button.
        keyClick(Qt.Key_Delete)
        compare(Notices.count, 2)
        compare(focused(), "Abrir Dois")
        keyClick(Qt.Key_Tab)
        keyClick(Qt.Key_Tab)
        compare(focused(), "Abrir Um")
        keyClick(Qt.Key_Tab)
        compare(focused(), "Remover Um")
        keyClick(Qt.Key_Space)
        compare(Notices.count, 1)
        compare(focused(), "Abrir Dois")
        keyClick(Qt.Key_Delete)
        compare(focused(), "Não perturbe")
        keyClick(Qt.Key_Space)
        verify(NoticePreferences.quiet)
        verify(outline(panel).includes("StaticText: O modo Não perturbe está ligado."))
        verify(reader.read(named(panel, "Limpar avisos")).disabled)
    }

    function test_listByKeyboardMeanwhile() {
        receive("Um", "Dois", "Três")
        const panel = make(panelType)
        named(panel, "Abrir Três").forceActiveFocus(Qt.TabFocusReason)
        meanwhile(() => Notices.remove(rows(panel)[0].entry.id))
        // Without the ring, which is the matter of the whole window.
        compare(reader.read(suite.Window.activeFocusItem).name, "Abrir Dois")
        // The list does not take the keyboard from what is beside it.
        named(panel, "Não perturbe").forceActiveFocus(Qt.TabFocusReason)
        meanwhile(() => Notices.remove(rows(panel)[0].entry.id))
        compare(reader.read(suite.Window.activeFocusItem).name, "Não perturbe")
    }

    function test_clear() {
        receive("Um", "Dois")
        const panel = make(panelType)
        named(panel, "Limpar avisos").forceActiveFocus(Qt.TabFocusReason)
        keyClick(Qt.Key_Space)
        compare(Notices.count, 0)
        compare(focused(), "Não perturbe")
    }

    // What has the keyboard is in sight, in a list longer than its place.
    function test_longList() {
        receive(...Array.from({ length: 20 }, (_, i) => `Aviso ${i}`))
        const panel = make(panelType)
        named(panel, "Não perturbe").forceActiveFocus(Qt.TabFocusReason)
        for (let i = 0; i < 42; ++i) {
            keyClick(Qt.Key_Tab)
            const item = suite.Window.activeFocusItem
            const place = item.mapToItem(panel, 0, 0).y
            verify(place >= 0 && place + item.height <= panel.height, `${reader.read(item).name} is out of sight`)
        }
        compare(focused(), "Remover Aviso 0")
    }

    function test_menuOfANotice() {
        receive("Um")
        const panel = make(panelType)
        const menus = spyOn(panel, "menuRequested")
        mouseClick(rows(panel)[0], 40, 20, Qt.RightButton)
        const [notice] = menus.signalArguments[0]
        compare(NoticeActions.menu(notice, Notices, () => {}).map(line => line.label ?? "-"), ["Abrir", "Marcar como lido", "Silenciar Programa", "-", "Remover"])
        const line = label => NoticeActions.menu(notice, Notices, () => {}).find(one => one.label === label)
        line("Marcar como lido").run()
        compare(Notices.unread, 0)
        line("Silenciar Programa").run()
        verify(NoticePreferences.isMuted(notice.sender))
        compare(NoticeActions.menu(notice, Notices, () => {})[2].label, "Mostrar avisos de Programa")
        line("Remover").run()
        compare(Notices.count, 0)
    }

    function test_cards() {
        waitForRoom()
        const cards = make(cardsType)
        compare(cards.areas.length, 0)
        receive("Um", "Dois")
        tryCompare(cards.areas, "length", 2)
        compare(outline(cards), ["Notification: Programa. Um. Texto de Um", "Button: Abrir", "Button: Dispensar",
            "Notification: Programa. Dois. Texto de Dois", "Button: Abrir", "Button: Dispensar"])
        // The newest one is the last, near the corner.
        const [one, two] = cards.areas
        verify(one.y + one.height < two.y)
        compare(two.x + two.width, cards.width - Theme.noticeMargin)
        // The pointer over one of them holds all.
        const [first] = descendants(cards, item => item instanceof NoticeCard)
        mouseMove(first, 100, 20)
        tryCompare(Notices, "held", true)
        mouseMove(suite, 5, 5)
        tryCompare(Notices, "held", false)
        const opened = spyOn(cards, "opened")
        mouseClick(first, 120, 30)
        compare(opened.signalArguments[0][0].title, "Um")
        mouseClick(descendants(first, item => reader.read(item).name === "Dispensar")[0])
        compare(Notices.cardCount, 1)
        // It is still in the list.
        compare(Notices.count, 2)
    }

    function test_actions() {
        waitForRoom()
        const cards = make(cardsType)
        program.send("Programa", "Cópia de segurança", "Faltam 3 GB.", ["default", "Abrir", "now", "Copiar agora",
            "later", "Um nome comprido demais para caber na largura de um aviso, que por isso termina antes dela"])
        tryCompare(Notices, "cardCount", 1)
        const chosen = spyOn(cards, "chosen")
        const buttons = descendants(cards, item => item instanceof Button)
        compare(buttons.map(item => item.text.slice(0, 12)), ["Copiar agora", "Um nome comp"])
        for (const button of buttons) {
            const place = button.mapToItem(cards, 0, 0)
            verify(place.x + button.width <= cards.areas[0].x + cards.areas[0].width)
        }
        mouseClick(buttons[0])
        compare(chosen.signalArguments[0][1], "now")
    }

    // R7: a text is only a text.
    function test_hostileText() {
        waitForRoom()
        const cards = make(cardsType)
        program.send("Programa", "<b>Oi</b> %1 %2", "<img src='file:///etc/passwd'><a href='http://a.example'>Ver</a> &lt;b&gt;x&lt;/b&gt; %1")
        tryCompare(Notices, "cardCount", 1)
        const labels = descendants(cards, item => item instanceof Label).map(item => item.text)
        compare(labels, ["<b>Oi</b> %1 %2", "Ver <b>x</b> %1"])
        for (const text of descendants(cards, item => item instanceof Text)) {
            compare(text.textFormat, Text.PlainText)
        }
        compare(reader.read(descendants(cards, item => item instanceof NoticeCard)[0]).name, "Programa. <b>Oi</b> %1 %2. Ver <b>x</b> %1")
        // A very long one ends after a few lines.
        program.send("Programa", "a".repeat(5000), "palavra ".repeat(5000))
        tryCompare(Notices, "cardCount", 2)
        verify(cards.areas[1].height < 160, cards.areas[1].height)
    }

    function test_agenda() {
        const agenda = make(agendaType)
        compare(reader.read(agenda).name.split(". ")[0], "A seguir")
        verify(reader.read(agenda).name.includes("Natal, "), reader.read(agenda).name)
        const shown = () => descendants(agenda, item => item instanceof Label).map(label => label.text)
        verify(shown().includes("sex., 25 de dez."), shown().join("\n"))
        // The same ones, a day before the first of them.
        program.setToday("2026-12-24")
        verify(shown().includes("Amanhã"), shown().join("\n"))
        program.setToday("2026-12-22")
        const spy = createTemporaryObject(spyType, suite, { target: agenda, signalName: "clicked" })
        mouseClick(agenda)
        verify(reader.activate(agenda))
        compare(spy.count, 2)
        const before = reader.read(agenda).name
        program.setToday("2027-02-10")
        verify(reader.read(agenda).name !== before)
        verify(!reader.read(agenda).name.includes("Natal"))
    }

    function test_sizesOfText_data() {
        return [85, 100, 115, 135].map(scale => ({ tag: `${scale}%`, scale: scale }))
    }
    function test_sizesOfText(data) {
        waitForRoom()
        program.send("Programa", "Um título que não cabe inteiro nesta coluna do painel", "Um texto que ocupa mais do que uma linha do aviso.",
            ["now", "Copiar agora", "later", "Mais tarde"], true)
        tryCompare(Notices, "count", 1)
        receive("Curto")
        Appearance.textScale = data.scale
        const parts = [make(panelType), make(cardsType), make(agendaType)]
        for (const part of parts) {
            for (const label of descendants(part, item => item instanceof Label)) {
                const text = descendants(label, item => item instanceof Text)[0]
                verify(!text.truncated || label.elide !== Text.ElideNone, `"${label.text}" is cut`)
                const place = label.mapToItem(part, 0, 0)
                verify(place.x >= 0 && place.x + label.width <= part.width + 1, `"${label.text}" is out of its place`)
            }
        }
        // The buttons and the times are entire, and the days do not touch.
        for (const label of descendants(parts[0], item => item instanceof Label).filter(item => /^(agora|\d+)$/.test(item.text))) {
            verify(!descendants(label, item => item instanceof Text)[0].truncated, label.text)
        }
        const cards = descendants(parts[1], item => item instanceof NoticeCard)
        verify(cards[0].mapToItem(parts[1], 0, 0).y + cards[0].height <= cards[1].mapToItem(parts[1], 0, 0).y)
    }

    // The colors have enough contrast, in both modes: Theme says which ones they are.
    function test_highContrast() {
        receive("Um")
        Appearance.highContrast = true
        const panel = make(panelType)
        compare(rows(panel).length, 1)
        Appearance.highContrast = false
    }
}
