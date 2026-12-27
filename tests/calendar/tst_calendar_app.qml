import QtQuick
import QtTest
import Orla
import Orla.App
import Orla.Calendar
import Orla.CalendarApp
import Orla.Settings

// Spec 0032: the window of the calendar beside of the prototype, by keyboard, with the pointer, and as an assistive
// program reads it.
TestCase {
    id: suite

    property var app: null
    property list<string> different: []

    name: "Calendar"
    when: windowShown
    width: 200
    height: 200
    visible: true

    Component { id: windowType; Main {} }

    function init() {
        // KWindowSystem looks for a compositor of its own.
        failOnWarning(/^(?!Failed to create wl_display|Could not find any platform plugin)/)
        Theme.motionRequested = false
        different = []
        calendar.setNow("2026-12-22T09:41:41")
        verify(calendar.store(""))
        tryVerify(() => all22().length === 0 && Events.problem === Events.None)
        Events.add("Café com a equipe", "2026-12-22", "10:30", "mare")
        Events.add("Aniversário da Ana", "2026-12-22", "", "coral")
        Events.add("Um evento com um nome bem comprido, que não cabe", "2026-12-09", "18:15", "ceu")
        Events.add("Almoço em família", "2026-12-25", "12:00", "mata")
        app = windowType.createObject(null)
        verify(app)
        app.requestActivate()
        tryCompare(app, "active", true)
        resize(900, 610)
    }
    function cleanup() {
        Appearance.textScale = 100
        app.destroy()
        otherProgram.store("Desktop", { WeekStart: 0, Hours24: true })
        tryVerify(() => Desktop.weekStart === 0 && Desktop.hours24)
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

    function all22() {
        return Agenda.items("2026-12-22")
    }
    function titles(day) {
        return Agenda.items(day).map(item => item.title)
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
    function press(name) {
        mouseClick(named(name))
        settle()
    }
    function texts(item) {
        return descendants(item, one => one instanceof Label).map(label => label.text)
    }
    function cells() {
        return all(DayCell)
    }
    function cell(day) {
        const [found] = cells().filter(cell => cell.day.id === day)
        verify(found, `no cell of ${day}`)
        return found
    }
    function chips(day) {
        return descendants(cell(day), item => item instanceof EventChip)
    }
    function field(name) {
        const [found] = all(TextField).filter(field => field.label === name)
        verify(found, `no field "${name}"`)
        return found
    }
    function isEditing() {
        return all(EventForm).length === 1
    }
    function month() {
        return all(MonthSheet)[0]
    }
    function message() {
        const [card] = all(AppMessage)
        return card ? descendants(card, item => item instanceof Label)[0].text : ""
    }
    function focused() {
        const item = app.activeFocusItem
        return item ? reader.read(item).name : ""
    }
    function type(text) {
        for (const letter of text) {
            keyClick(letter)
        }
    }

    // Beside of its number, where it never has an event.
    function pressDay(day) {
        mouseClick(cell(day), 50, 12)
        settle()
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
    // Of a text, only where it is drawn, and its middle. The one that is cut ends somewhere else.
    function checkText(container, [text, wanted, size, weight], what = text) {
        const [label] = descendants(container, item => item instanceof Label && item.text === text)
        verify(label, `no text "${text}" but ${texts(container)}`)
        const at = place(label)
        check([at[0], at[1] + at[3] / 2, label.drawnWidth], [wanted[0], wanted[1] + wanted[3] / 2, wanted[2]], what,
              label.truncated ? [0, 1] : [0, 1, 2])
        fuzzyCompare(label.size, size, .01)
        compare(`${label.weight}`, weight, what)
        return label
    }

    // R1.
    function test_measures_data() {
        return Object.keys(prototype).map(tag => ({ tag: tag }))
    }
    function test_measures({ tag }) {
        const wanted = prototype[tag]
        const [, , width, height] = wanted.window
        if (tag === "wide") {
            Events.add("Dentista", "2026-12-22", "15:00", "ameixa")
            Events.add("Jantar", "2026-12-22", "19:00", "sol")
        }
        if (tag === "longMonth") {
            Events.add("Um", "2026-08-14", "", "mare")
            Events.add("Dois", "2026-08-14", "08:00", "coral")
        }
        if (tag === "weekFromMonday") {
            otherProgram.store("Desktop", { WeekStart: 1 })
            tryVerify(() => Desktop.weekStart === 1)
        }
        resize(width, height)
        const day = { longMonth: "2026-08-14", free: "2026-12-10", long: "2026-12-09" }[tag]
        if (day) {
            app.requested([day])
        }
        if (tag === "new" || tag === "smallEdit") {
            app.edit(null, "2026-12-22")
        } else if (tag === "edit") {
            app.edit(all22()[1], "2026-12-22")
        }
        settle()
        // The page of a small window may have gone to what has the keyboard.
        all(Page)[0].contentY = 0
        mouseMove(app.contentItem, 1, 1)
        settle()

        const [first, second] = all(ContentSheet)
        check(place(first), wanted.month, "month")
        check(place(second), wanted.side, "side")
        checkText(first, wanted.title)
        for (const [name, at] of wanted.buttons) {
            check(place(named(name)), at, name)
        }
        for (const [, ...text] of wanted.head) {
            checkText(first, text)
        }
        compare(cells().length, wanted.days.length)
        cells().forEach((cell, i) => {
            const { day, place: at, number, items } = wanted.days[i]
            compare(cell.day.id, day)
            check(place(cell), at, day)
            const [label] = descendants(cell, item => item instanceof Label)
            check(place(label.parent), number[0], `number of ${day}`)
            check([place(label)[0], label.drawnWidth], [number[2][0], number[2][2]], `digits of ${day}`, [0, 1])
            compare(label.text, number[1])
            compare(`${label.weight}`, number[4], day)
            const found = chips(day)
            const more = items.length > found.length ? 1 : 0
            compare(found.length + more, items.length, `items of ${day}`)
            found.forEach((chip, n) => {
                check(place(chip), items[n][0], `item ${n} of ${day}`)
                compare(texts(chip)[0], items[n][1].replace(/^(\d\d:\d\d)(?=\S)/, "$1 "))
            })
            if (more) {
                const [, text, at] = items[items.length - 1]
                const [rest] = descendants(cell, item => item instanceof Label).slice(-1)
                compare(rest.text, text)
                check(place(rest), [at[0], at[1] + at[3] / 2 - rest.height / 2, rest.width, rest.height], `rest of ${day}`)
            }
        })
        for (const text of wanted.texts) {
            checkText(second, text)
        }
        all(EventRow).forEach((row, i) => check(place(row), wanted.items[i]?.[0], `row ${i}`))
        all(TextField).forEach((field, i) => check(place(field), wanted.fields[i], `field ${i}`))
        const colors = all(Swatch)
        compare(colors.map(color => color.text), wanted.colors.map(color => color[0]))
        colors.forEach((color, i) => check(place(color), wanted.colors[i][1], color.text))
        for (const [name, at] of wanted.sideButtons) {
            check(place(named(name)), at, name)
        }
        compare(different.join("\n"), "")
    }

    // --- With the keyboard ---

    // R2 and R9.
    function test_keyboard() {
        compare(app.title, "Calendário")
        compare(focused(), "terça-feira, 22 de dezembro, Aniversário da Ana, Café com a equipe, hoje")
        // As in the design, without the mark of the keyboard before somebody uses it.
        verify(!app.activeFocusItem.visualFocus)
        const go = (key, day, modifiers = Qt.NoModifier) => {
            keyClick(key, modifiers)
            compare(app.chosen, day)
            compare(app.activeFocusItem, cell(day))
            verify(app.activeFocusItem.visualFocus)
        }
        go(Qt.Key_Right, "2026-12-23")
        go(Qt.Key_Down, "2026-12-30")
        go(Qt.Key_Down, "2027-01-06")
        verify(texts(month()).includes("Janeiro de 2027"))
        go(Qt.Key_Left, "2027-01-05")
        go(Qt.Key_Up, "2026-12-29")
        verify(texts(month()).includes("Dezembro de 2026"))
        keyClick(Qt.Key_PageDown)
        keyClick(Qt.Key_PageDown)
        verify(texts(month()).includes("Fevereiro de 2027"))
        compare(app.chosen, "2026-12-29")
        press("Hoje")
        compare(app.chosen, "2026-12-22")
        verify(texts(month()).includes("Dezembro de 2026"))

        // One stop for all the days, and then the events of the chosen one.
        cell("2026-12-22").forceActiveFocus(Qt.TabFocusReason)
        const stops = []
        for (let i = 0; i < 7; ++i) {
            keyClick(Qt.Key_Tab)
            stops.push(focused())
        }
        compare(stops.slice(0, 3), ["Aniversário da Ana, Dia todo", "Café com a equipe, 10:30", "Novo evento"])
        compare(stops.slice(-3), ["Mês anterior", "Próximo mês", "terça-feira, 22 de dezembro, Aniversário da Ana, Café com a equipe, hoje"])
        keyClick(Qt.Key_N)
        verify(isEditing())
        compare(focused(), "Título")
        keyClick(Qt.Key_Escape)
        verify(!isEditing())
        compare(app.activeFocusItem, cell("2026-12-22"))
        keyClick(Qt.Key_Return)
        verify(isEditing())
        keyClick(Qt.Key_Escape)
        keyClick(Qt.Key_N, Qt.ControlModifier)
        verify(isEditing())
        // Everything of an event, without the pointer.
        type("dentista")
        keyClick(Qt.Key_Tab)
        compare(focused(), "Data")
        keyClick(Qt.Key_Up)
        compare(field("Data").text, "23/12/2026")
        keyClick(Qt.Key_Tab)
        compare(focused(), "Horário")
        type("15h30")
        keyClick(Qt.Key_Tab)
        compare(field("Horário").text, "15:30")
        compare(focused(), "Maré")
        keyClick(Qt.Key_Right)
        keyClick(Qt.Key_Right)
        compare(focused(), "Sol")
        keyClick(Qt.Key_Space)
        keyClick(Qt.Key_Tab)
        while (focused() !== "Salvar") {
            keyClick(Qt.Key_Tab)
        }
        keyClick(Qt.Key_Return)
        verify(!isEditing())
        compare(message(), "Evento criado")
        compare(app.activeFocusItem, cell("2026-12-23"))
        const [item] = Agenda.items("2026-12-23")
        compare([item.title, item.day, item.time, item.color].join(), "dentista,2026-12-23,15:30,sol")
        verify(/SUMMARY:dentista\r\n/.test(calendar.stored()))
        verify(calendar.stored().includes("20261223T153000"))
        // And back.
        keyClick(Qt.Key_Z, Qt.ControlModifier)
        compare(message(), "Desfeito")
        compare(titles("2026-12-23"), [])
    }

    // --- With the pointer ---

    function test_pointer() {
        pressDay("2026-12-14")
        compare(app.chosen, "2026-12-14")
        verify(!isEditing())
        verify(texts(all(DayList)[0]).includes("Dia livre. Dê um clique duplo em qualquer data para marcar algo."))
        // A day of another month brings its month.
        pressDay("2027-01-02")
        verify(texts(month()).includes("Janeiro de 2027"))
        press("Mês anterior")
        mouseDoubleClickSequence(cell("2026-12-15"))
        verify(isEditing())
        compare(field("Data").text, "15/12/2026")
        // While the form is open, the month chooses its day.
        pressDay("2026-12-17")
        verify(isEditing())
        compare(field("Data").text, "17/12/2026")
        // Nothing was written yet, so an event takes its place.
        mouseClick(chips("2026-12-25")[1])
        compare(field("Título").text, "Almoço em família")
        compare(field("Horário").text, "12:00")
        compare(all(Swatch).filter(color => color.checked).map(color => color.text), ["Mata"])
        field("Título").text = "Almoço"
        // And now it stays.
        mouseClick(chips("2026-12-22")[1])
        compare(field("Título").text, "Almoço")
        compare(field("Data").text, "22/12/2026")
        press("Cancelar")
        verify(!app.activeFocusItem.visualFocus)
        compare(titles("2026-12-25"), ["Natal", "Almoço em família"])

        // From the list of the day.
        press("Café com a equipe, 10:30")
        field("Título").text = "Café"
        press("Céu")
        press("Salvar")
        compare(message(), "Evento atualizado")
        compare(titles("2026-12-22"), ["Aniversário da Ana", "Café"])
        compare(all22()[1].color, "ceu")
        press("Café, 10:30")
        press("Excluir evento")
        compare(message(), "Evento excluído. Ctrl+Z traz de volta.")
        compare(titles("2026-12-22"), ["Aniversário da Ana"])
        keyClick(Qt.Key_Z, Qt.ControlModifier)
        keyClick(Qt.Key_Z, Qt.ControlModifier)
        compare(titles("2026-12-22"), ["Aniversário da Ana", "Café com a equipe"])
        // A holiday is not one of them.
        pressDay("2026-12-25")
        const row = named("Natal, Data comemorativa")
        mouseClick(row)
        verify(!isEditing())
        verify(!row.activeFocus)
        mouseClick(chips("2026-12-25")[0])
        verify(!isEditing())
        compare(app.chosen, "2026-12-25")
    }
    function carry(chip, to, letGo = true) {
        const from = chip.mapToItem(app.contentItem, 10, 8)
        const at = to instanceof Item ? to.mapToItem(app.contentItem, 30, 50) : to
        mousePress(app.contentItem, from.x, from.y)
        for (const part of [.05, .5, 1]) {
            mouseMove(app.contentItem, from.x + (at.x - from.x) * part, from.y + (at.y - from.y) * part)
        }
        if (letGo) {
            mouseRelease(app.contentItem, at.x, at.y)
        }
        settle()
    }
    function test_dragging() {
        carry(chips("2026-12-22")[1], cell("2026-12-16"), false)
        verify(cell("2026-12-16").wanted)
        compare(chips("2026-12-22").length, 2)
        const copies = descendants(month(), item => item instanceof EventChip && item.entry.title === "Café com a equipe")
        compare(copies.length, 2)
        mouseRelease(app.contentItem, 0, 0) // Where it is let go is where it was moved last.
        settle()
        compare(titles("2026-12-16"), ["Café com a equipe"])
        compare(Agenda.items("2026-12-16")[0].time, "10:30")
        compare(app.chosen, "2026-12-16")
        verify(!isEditing())
        compare(cells().filter(cell => cell.wanted).length, 0)
        // Onto its own day, or out of the month, nothing happens. And a holiday stays where it is.
        carry(chips("2026-12-16")[0], cell("2026-12-16"))
        carry(chips("2026-12-16")[0], Qt.point(800, 300))
        carry(chips("2026-12-25")[0], cell("2026-12-24"))
        compare(titles("2026-12-16"), ["Café com a equipe"])
        compare(titles("2026-12-24"), [])
        verify(!isEditing())
        // The event of the form takes the form with it.
        mouseClick(chips("2026-12-16")[0])
        verify(isEditing())
        carry(chips("2026-12-16")[0], cell("2026-12-17"))
        compare(field("Data").text, "17/12/2026")
        carry(chips("2026-12-22")[0], cell("2026-12-18"))
        compare(field("Data").text, "17/12/2026")
        press("Cancelar")
        // It is gone while the pointer has it.
        carry(chips("2026-12-17")[0], cell("2026-12-19"), false)
        calendar.store("")
        tryVerify(() => titles("2026-12-17").length === 0)
        settle()
        compare(cells().filter(cell => cell.wanted).length, 0)
        mouseRelease(app.contentItem, 100, 100)
        compare(titles("2026-12-19"), [])
    }

    // --- What is written ---

    function test_mistakes() {
        keyClick(Qt.Key_N)
        field("Data").text = "31/02/2026"
        field("Horário").text = "25:00"
        press("Salvar")
        verify(isEditing())
        compare(field("Título").error, "Dê um título ao evento")
        compare(field("Data").error, "Escreva dia, mês e ano, como 24/12/2026")
        compare(field("Horário").error, "Escreva a hora e os minutos, como 15:30")
        compare(focused(), "Título")
        verify(all(Page)[0].contains(named("Salvar")) || named("Salvar").visible)
        type("a")
        compare(field("Título").error, "")
        keyClick(Qt.Key_Return)
        compare(focused(), "Data")
        // What is half taken away is not another year.
        field("Data").text = "27/12/2026"
        for (let i = 0; i < 5; ++i) {
            keyClick(Qt.Key_Backspace)
        }
        compare(field("Data").text, "27/12")
        keyClick(Qt.Key_Tab)
        compare(field("Data").text, "27/12/2026")
        keyClick(Qt.Key_Tab, Qt.ShiftModifier)
        compare(focused(), "Data")
        keyClick(Qt.Key_A, Qt.ControlModifier)
        type("1/3")
        compare(field("Data").error, "")
        keyClick(Qt.Key_Return)
        compare(focused(), "Horário")
        type("8")
        keyClick(Qt.Key_Backspace)
        keyClick(Qt.Key_Return)
        verify(!isEditing())
        compare(titles("2026-03-01"), ["a"])
        verify(texts(month()).includes("Março de 2026"))
        // The arrows change the time by five minutes, also around midnight.
        keyClick(Qt.Key_N)
        keyClick(Qt.Key_Tab)
        keyClick(Qt.Key_Tab)
        type("23:58")
        keyClick(Qt.Key_Up)
        compare(field("Horário").text, "00:03")
        keyClick(Qt.Key_Down)
        compare(field("Horário").text, "23:58")
        keyClick(Qt.Key_Escape)
        verify(!isEditing())
    }

    // --- With the rest of the computer ---

    // R4.
    function test_files() {
        const good = calendar.stored()
        // Of another program.
        calendar.store(good.replace("SUMMARY:Aniversário da Ana", "SUMMARY:Aniversário do Beto"))
        tryVerify(() => titles("2026-12-22").includes("Aniversário do Beto"))
        settle()
        compare(texts(chips("2026-12-22")[0]), ["Aniversário do Beto"])
        calendar.store(good.slice(0, good.length / 2) + "\r\nnot a calendar")
        tryVerify(() => Events.problem === Events.Damaged)
        settle()
        const [strip] = all(TroubleStrip)
        verify(strip.text.startsWith("Parte do arquivo de eventos"))
        const before = calendar.files().length
        press("Novo evento")
        type("a")
        keyClick(Qt.Key_Return)
        compare(calendar.files().length, before + 1)
        verify(calendar.files().some(name => name.startsWith("calendar-damaged-")))
        settle()
        compare(all(TroubleStrip).length, 0)
        // It cannot be stored: the form stays with what was written.
        keyClick(Qt.Key_N)
        type("b")
        calendar.allow(false)
        ignoreWarning(/The calendar was not stored/)
        keyClick(Qt.Key_Return)
        const said = message()
        const stays = isEditing() && field("Título").text === "b"
        calendar.allow(true)
        compare(said, "Não foi possível salvar a mudança")
        verify(stays)
        keyClick(Qt.Key_Return)
        verify(!isEditing())
        // Another program took it away while it was in the form.
        press("Novo evento")
        type("c")
        keyClick(Qt.Key_Return)
        app.edit(all22().find(item => item.title === "c"), "2026-12-22")
        calendar.store("")
        tryVerify(() => all22().length === 0)
        type("d")
        keyClick(Qt.Key_Return)
        compare(titles("2026-12-22"), ["cd"])
    }
    // R7.
    function test_requests() {
        app.requested(["2027-02-28"])
        compare(app.chosen, "2027-02-28")
        verify(texts(month()).includes("Fevereiro de 2027"))
        compare(app.activeFocusItem, cell("2027-02-28"))
        app.requested([])
        compare(app.chosen, "2027-02-28")
        app.requested(["nothing"])
        compare(app.chosen, "2026-12-22")
        keyClick(Qt.Key_N)
        type("x")
        app.requested(["2027-02-28"])
        verify(isEditing())
        compare(field("Título").text, "x")
        compare(app.chosen, "2026-12-22")
        press("Cancelar")
        keyClick(Qt.Key_N)
        app.requested(["2027-02-28"])
        verify(!isEditing())
        // The month that is shown stays at midnight.
        app.requested(["2026-12-31"])
        calendar.setNow("2027-01-01T00:00:01")
        settle()
        verify(texts(month()).includes("Dezembro de 2026"))
        verify(cell("2027-01-01").day.today)
        compare(app.chosen, "2026-12-31")
        press("Hoje")
        verify(texts(month()).includes("Janeiro de 2027"))
    }
    // R8.
    function test_preferences() {
        otherProgram.store("Desktop", { Hours24: false })
        tryVerify(() => !Desktop.hours24)
        settle()
        const time = Agenda.timeOf(all22()[1])
        verify(time !== "10:30" && time.startsWith("10:30"), time)
        verify(texts(chips("2026-12-22")[1])[0].startsWith(time))
        app.edit(all22()[1], "2026-12-22")
        compare(field("Horário").text, time)
        press("Salvar")
        compare(all22()[1].time, "10:30")
        otherProgram.store("Desktop", { WeekStart: 1 })
        tryVerify(() => Desktop.weekStart === 1)
        settle()
        compare(cells()[0].day.id, "2026-11-30")
        compare(texts(month()).slice(2, 9), ["Seg", "Ter", "Qua", "Qui", "Sex", "Sáb", "Dom"])
    }

    // --- For everyone ---

    // R9: nothing of the sheets goes out of them or over another, in any size of the window and of the text.
    function test_sizes_data() {
        const sizes = [[420, 420], [560, 500], [722, 420], [723, 420], [900, 610], [1600, 900]]
        return [85, 100, 135].reduce((all, scale) => all.concat(sizes.map(([width, height]) =>
            ({ tag: `${width}x${height} at ${scale}`, width: width, height: height, scale: scale }))), [])
    }
    function test_sizes({ width, height, scale }) {
        Appearance.textScale = scale
        tryVerify(() => Math.abs(Theme.f2 - 13.5 * scale / 100) < .1)
        for (const title of ["1", "2", "3", "4", "5"]) {
            Events.add(title, "2026-12-22", "", "sol")
        }
        for (const isEditing of [false, true]) {
            if (isEditing) {
                app.edit(all22()[0], "2026-12-22")
            }
            resize(width, height)
            const page = all(Page)[0]
            verify(page.contentWidth <= page.width)
            const [first, second] = all(ContentSheet)
            for (const sheet of [first, second]) {
                const items = descendants(sheet, item => item instanceof Label || item instanceof Button || item instanceof IconButton
                    || item instanceof TextField || item instanceof Swatch).filter(item => !(item instanceof Label && item.truncated))
                verify(items.length > 3)
                for (const item of items) {
                    const at = item.mapToItem(sheet, 0, 0)
                    const right = at.x + (item instanceof Label && item.horizontalAlignment === Text.AlignLeft ? item.drawnWidth : item.width)
                    verify(at.x >= 0 && right <= sheet.width + 1, `${item.text ?? item} at ${at.x} to ${right} of ${sheet.width}`)
                    if (!isInFlickable(item, sheet)) {
                        verify(at.y >= 0 && at.y + item.height <= sheet.height + 1, `${item.text ?? item} at ${at.y} of ${sheet.height}`)
                    }
                }
            }
            for (const cell of cells()) {
                const texts = descendants(cell, item => item instanceof Label).map(item => [item.mapToItem(cell, 0, 0).y, item.height, item.text])
                texts.forEach(([y, height, text], i) => {
                    verify(y + height <= cell.height + 1, `${text} of ${cell.day.id}: ${y + height} of ${cell.height}`)
                    verify(i === 0 || y >= texts[i - 1][0] + texts[i - 1][1] - 1, `${text} over ${texts[i - 1]?.[2]}`)
                })
            }
            // "mais N" has the ones that do not fit.
            const some = chips("2026-12-22").length
            compare(texts(cell("2026-12-22")).slice(-1)[0], some === 7 ? texts(chips("2026-12-22")[6])[0] : `mais ${7 - some}`)
        }
    }
    function isInFlickable(item, sheet) {
        for (let one = item.parent; one && one !== sheet; one = one.parent) {
            if (one instanceof Flickable) {
                return true
            }
        }
        return false
    }
    // A low window goes to what has the keyboard.
    function test_smallWindow() {
        resize(420, 420)
        const page = all(Page)[0]
        const isSeen = item => {
            const y = item.mapToItem(page, 0, 0).y
            return y >= 0 && y + item.height <= page.height
        }
        for (const [key, day] of [[Qt.Key_Down, "2026-12-29"], [Qt.Key_Up, "2026-12-22"], [Qt.Key_Up, "2026-12-15"], [Qt.Key_Up, "2026-12-08"], [Qt.Key_Up, "2026-12-01"]]) {
            keyClick(key)
            compare(app.chosen, day)
            tryVerify(() => isSeen(cell(day)), 1000, day)
        }
        keyClick(Qt.Key_N)
        tryVerify(() => isSeen(field("Título")))
        for (let i = 0; i < 6; ++i) {
            keyClick(Qt.Key_Tab)
            tryVerify(() => isSeen(app.activeFocusItem), 1000, focused())
        }
    }
    function test_assistiveProgram() {
        const day = reader.read(cell("2026-12-22"))
        compare(day.role, "Cell")
        verify(day.selected)
        verify(!reader.read(cell("2026-12-23")).selected)
        compare(reader.read(cell("2026-12-25")).name, "sexta-feira, 25 de dezembro, Natal, Almoço em família")
        verify(reader.activate(cell("2026-12-09")))
        compare(app.chosen, "2026-12-09")
        verify(reader.activate(named("Um evento com um nome bem comprido, que não cabe, 18:15")))
        verify(isEditing())
        compare(field("Título").text, "Um evento com um nome bem comprido, que não cabe")
        compare(reader.read(all(Swatch)[0]).role, "RadioButton")
        verify(reader.activate(named("Excluir evento")))
        compare(titles("2026-12-09"), [])
    }
    function luminance(color) {
        const [r, g, b] = [color.r, color.g, color.b].map(part => part <= .04045 ? part / 12.92 : Math.pow((part + .055) / 1.055, 2.4))
        return .2126 * r + .7152 * g + .0722 * b
    }
    function contrast(first, second) {
        const [low, high] = [luminance(first), luminance(second)].sort((a, b) => a - b)
        return (high + .05) / (low + .05)
    }
    // R9: small texts need 4.5:1.
    function test_contrast_data() {
        return [{ tag: "light", theme: "light", high: false }, { tag: "dark", theme: "dark", high: false },
                { tag: "high light", theme: "light", high: true }, { tag: "high dark", theme: "dark", high: true }]
    }
    function test_contrast({ theme, high }) {
        otherProgram.store("Appearance", { Theme: theme, HighContrast: high })
        tryVerify(() => Theme.dark === (theme === "dark") && Theme.highContrast === high)
        for (const color of ["mare", "coral", "sol", "mata", "ceu", "ameixa"]) {
            Events.add(color, "2026-12-16", "", color)
        }
        resize(1200, 1100)
        for (const day of ["2026-12-16", "2026-12-22", "2026-12-25"]) {
            for (const chip of chips(day)) {
                const [label] = descendants(chip, item => item instanceof Label)
                const found = contrast(label.color, chip.color)
                verify(found >= 4.5, `${label.text}: ${found}`)
            }
        }
        // The ones that a day does not show.
        for (const item of Agenda.items("2026-12-16")) {
            const [chip] = chips("2026-12-22")
            chip.entry = item
            const found = contrast(descendants(chip, one => one instanceof Label)[0].color, chip.color)
            verify(found >= 4.5, `${item.title}: ${found}`)
        }
        otherProgram.store("Appearance", { Theme: "light", HighContrast: false })
        tryVerify(() => !Theme.dark && !Theme.highContrast)
    }
}
