import QtQuick
import QtTest
import Orla
import Orla.App
import Orla.ClockApp
import Orla.Services
import Orla.Settings

// Spec 0031: the window of the clock beside of the prototype, by keyboard, with the pointer, and as an assistive program
// reads it.
TestCase {
    id: suite

    property var app: null
    property list<string> different: []

    name: "Clock"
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
        otherProgram.store("Clock", { Cities: "America/Noronha Europe/Lisbon Asia/Tokyo" })
        otherProgram.store("Timer", { Total: 300, Left: 300000, Started: "" })
        otherProgram.store("Stopwatch", { Kept: 0, Started: "", Laps: "" })
        tryVerify(() => !Stopwatch.begun && Countdown.total === 300 && Countdown.left() === 300000)
        app = windowType.createObject(null)
        verify(app)
        app.requestActivate()
        tryCompare(app, "active", true)
        tryCompare(app.world, "count", 3)
        resize(580, 540)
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
    function press(names) {
        for (const name of names.split(" ")) {
            mouseClick(named(name.replace(/_/g, " ")))
        }
        settle()
    }
    function shownPage() {
        return all(app.page === 0 ? WorldPage : app.page === 1 ? WatchPage : TimerPage)[0]
    }
    function texts(item = shownPage()) {
        return descendants(item, one => one instanceof Label).map(label => label.text)
    }
    function overlay(type) {
        return descendants(app.contentItem.Window.window.Overlay?.overlay ?? app.contentItem.parent, item => item instanceof type)
    }
    function cities() {
        return all(CityRow).map(row => row.entry.name)
    }
    function message() {
        const [card] = all(AppMessage)
        return card ? descendants(card, item => item instanceof Label)[0].text : ""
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
        const [, , width, height] = wanted.window
        const watch = { ready: [0, ""], laps: [83450, "75200 41030 20500"], longWatch: [3723050, "3700000"] }[tag]
        const timer = { paused: [300, 90000], timerWide: [3600, 3600000] }[tag]
        if (watch) {
            otherProgram.store("Stopwatch", { Kept: watch[0], Laps: watch[1] })
            tryVerify(() => Stopwatch.time() === watch[0])
        }
        if (timer) {
            otherProgram.store("Timer", { Total: timer[0], Left: timer[1] })
            tryVerify(() => Countdown.left() === timer[1])
        }
        app.page = wanted.page
        resize(width, height)
        const page = shownPage()
        if (app.page === 0) {
            const moment = new Date(2026, 11, 22, 9, 41, 41)
            page.clock.setNow(moment)
            app.world.setNow(moment)
        }
        mouseMove(app.contentItem, 1, 1)
        settle()

        const [tabs] = all(SegmentedControl)
        const isSmall = width < 372
        if (isSmall) {
            // There the tabs of the design are wider than the window.
            verify(place(tabs)[0] >= 6 && place(tabs)[0] + tabs.width <= width - 6)
        } else {
            check(place(tabs), wanted.tabs, "tabs")
            const buttons = descendants(tabs, item => item.modelData !== undefined)
            buttons.forEach((button, i) => {
                const [at, words, symbol] = wanted.segments[i]
                check(place(button), at, `tab ${i}`)
                // The one of the design begins with the symbol, which has 15 px and a gap of 7.
                checkText(button, [words[0], [words[1][0] + 22, words[1][1], words[1][2] - 22, words[1][3]]])
                check(place(descendants(button, item => item instanceof Icon)[0]), symbol, `symbol ${i}`)
            })
        }
        const [sheet] = all(ContentSheet)
        check(place(sheet), wanted.sheet, "sheet")
        // In a low window, the timer of the design begins above of what can be seen.
        const down = tag === "timerSmall" ? wanted.sheet[1] + 20 - wanted.dial[1] : 0
        const moved = at => [at[0], at[1] + down, at[2], at[3]]
        const [dial] = descendants(sheet, item => item instanceof Dial || item.objectName === "ring")
        if (wanted.dial) {
            check(place(dial), moved(wanted.dial), "dial")
        }
        const labels = descendants(page, item => item instanceof Label)
        for (const [text, at, size] of wanted.texts) {
            // The three texts of a lap are compared one by one.
            if (text.startsWith("Volta")) {
                continue
            }
            // The first lap has the same time twice.
            const far = label => Math.abs(place(label)[0] + label.width - at[0] - at[2])
            const [label] = labels.filter(label => label.text === text).sort((a, b) => far(a) - far(b))
            verify(label, `no "${text}" in ${texts()}`)
            if (app.page === 1 && isSmall && text === texts()[0]) {
                // In the design it is wider than the window.
                verify(label.drawnWidth <= width - 12 - 40 + 1)
                continue
            }
            // A row of the laps ends on a whole pixel here, and at 38.58 in the design.
            const row = labels.indexOf(label) > 0 && app.page === 1 ? Math.round((at[1] - wanted.list[1]) / 38.58) : 0
            checkText(page, [text, [at[0], at[1] + down + row * .42, at[2], at[3]]], text, label)
            fuzzyCompare(label.size, size, .01)
        }
        for (const [name, at, isOff] of wanted.buttons) {
            const button = named(name)
            check(place(button), moved(at), name)
            compare(!button.enabled, isOff, name)
        }
        all(CityRow).forEach((row, i) => check(place(row), wanted.rows[i], `row ${i}`))
        if (app.page === 1) {
            const [list] = descendants(page, item => item instanceof ListView)
            check(place(list), wanted.list, "list")
        }
        compare(different.join("\n"), "")
    }

    // --- The time ---

    // R2 and R3.
    function test_cities() {
        compare(cities(), ["Fernando de Noronha", "Lisboa", "Tóquio"])
        mouseClick(named("Adicionar cidade"))
        compare(menuItems(), ["Manaus", "Rio Branco", "São Paulo", "Buenos Aires", "Nova York", "Los Angeles", "Londres", "Paris", "Luanda",
            "Dubai", "Sydney", "Outra cidade…"])
        pick("Paris")
        compare(cities(), ["Fernando de Noronha", "Lisboa", "Tóquio", "Paris"])
        // The row has its button only while it is in use, and then the time makes room for it.
        const row = all(CityRow)[1]
        const [time] = descendants(row, item => item instanceof Label && item.text === row.entry.time)
        const before = time.x
        const button = named("Remover Lisboa")
        const hidden = button.opacity
        verify(hidden < .01)
        mouseMove(row, 30, 20)
        tryCompare(button, "opacity", 1)
        verify(time.x + time.width < button.x)
        mouseMove(app.contentItem, 1, 1)
        tryCompare(button, "opacity", hidden)
        compare(time.x, before)
        mouseClick(button)
        compare(cities(), ["Fernando de Noronha", "Tóquio", "Paris"])
        compare(focused(), "Remover Tóquio")
        keyClick(Qt.Key_Delete)
        compare(focused(), "Remover Paris")
        keyClick(Qt.Key_Space)
        compare(focused(), "Remover Fernando de Noronha")
        keyClick(Qt.Key_Return)
        compare(cities(), [])
        compare(focused(), "Adicionar cidade")
        // The next window has the same ones.
        otherProgram.store("Clock", { Cities: "Asia/Dubai" })
        tryVerify(() => cities().join() === "Dubai")
    }
    function menuItems() {
        const [menu] = descendants(everything(), item => item instanceof MenuContent)
        return menu ? descendants(menu, item => item instanceof MenuItemButton).map(item => item.text) : []
    }
    function everything() {
        let item = app.contentItem
        while (item.parent) {
            item = item.parent
        }
        return item
    }
    function pick(text) {
        const [menu] = descendants(everything(), item => item instanceof MenuContent)
        const [item] = descendants(menu, one => one instanceof MenuItemButton && one.text === text)
        verify(item, `no "${text}" in ${menuItems()}`)
        mouseClick(item)
        tryVerify(() => menuItems().length === 0)
        settle()
    }
    function dialog() {
        const [body] = descendants(everything(), item => item instanceof DialogBody)
        return body ?? null
    }
    function options() {
        return descendants(dialog(), item => item.modelData?.zone !== undefined).sort((a, b) => a.y - b.y)
    }
    function type(text) {
        for (const letter of text) {
            keyClick(letter)
        }
    }
    function test_anotherCity() {
        mouseClick(named("Adicionar cidade"))
        pick("Outra cidade…")
        tryVerify(() => dialog() !== null)
        settle()
        compare(focusedName(), "Cidade ou país")
        type("india")
        settle()
        compare(options().slice(0, 2).map(option => option.text), ["Indianápolis, Estados Unidos", "Calcutá, Índia"])
        keyClick(Qt.Key_Escape) // Empties the field first.
        type("zurique")
        compare(options().map(option => option.text), ["Zurique, Suíça"])
        keyClick(Qt.Key_Return)
        tryVerify(() => dialog() === null)
        compare(cities(), ["Fernando de Noronha", "Lisboa", "Tóquio", "Zurique"])
        // By the arrows, without leaving the field.
        mouseClick(named("Adicionar cidade"))
        pick("Outra cidade…")
        settle()
        type("nova")
        const names = options().map(option => option.modelData.name)
        verify(names.length > 1, `${names}`)
        keyClick(Qt.Key_Down)
        keyClick(Qt.Key_Return)
        tryVerify(() => dialog() === null)
        compare(cities()[4], names[1])
        // It is out of the window, which goes there.
        const row = all(CityRow)[4]
        const at = row.mapToItem(shownPage(), 0, 0).y
        verify(at >= 0 && at + row.height <= shownPage().height, `${at}`)
        // Nothing to add.
        mouseClick(named("Adicionar cidade"))
        pick("Outra cidade…")
        settle()
        type("xyzw")
        compare(options().length, 0)
        verify(texts(dialog()).includes("Nenhuma cidade com esse nome"))
        keyClick(Qt.Key_Return)
        verify(dialog() !== null)
        keyClick(Qt.Key_Escape)
        keyClick(Qt.Key_Escape)
        tryVerify(() => dialog() === null)
        compare(cities().length, 5)
    }
    // More cities than fit in a low window: the menu scrolls.
    function test_longMenu() {
        resize(360, 420)
        keyClick(Qt.Key_Tab)
        keyClick(Qt.Key_Space)
        const [menu] = descendants(everything(), item => item instanceof MenuContent)
        const at = menu.mapToItem(app.contentItem, 0, 0)
        verify(at.y >= 0 && at.y + menu.height <= app.height, `${at.y}, ${menu.height} of ${app.height}`)
        const isSeen = item => {
            const top = item.mapToItem(menu, 0, 0).y
            return top >= 0 && top + item.height <= menu.height
        }
        const items = descendants(menu, item => item instanceof MenuItemButton)
        verify(isSeen(items[0]) && items[0].activeFocus)
        verify(!isSeen(items[items.length - 1]))
        keyClick(Qt.Key_End)
        verify(isSeen(items[items.length - 1]) && items[items.length - 1].activeFocus)
        keyClick(Qt.Key_Down) // Around to the first one.
        verify(isSeen(items[0]) && items[0].activeFocus)
        for (let i = 1; i < 10; ++i) {
            keyClick(Qt.Key_Down)
        }
        verify(isSeen(items[9]) && items[9].activeFocus)
        mouseWheel(menu, 60, 60, 0, 1200)
        tryVerify(() => isSeen(items[0]))
        const [bar] = descendants(menu, item => item instanceof ScrollBar)
        verify(bar.visible)
        keyClick(Qt.Key_Escape)
        compare(focused(), "Adicionar cidade")
        // With enough room there is no bar.
        resize(580, 700)
        keyClick(Qt.Key_Space)
        verify(!descendants(everything(), item => item instanceof MenuContent)[0].children.some(one => one instanceof ScrollBar && one.visible))
        keyClick(Qt.Key_Escape)
    }
    function focusedName() {
        return app.activeFocusItem ? reader.read(app.activeFocusItem).name : ""
    }
    function test_secondsMove() {
        Appearance.motion = false
        tryVerify(() => !Theme.motionEnabled)
        const page = shownPage()
        const before = page.clock.time
        tryVerify(() => page.clock.time !== before, 1500)
        const [dial] = all(Dial)
        // Without motion, once in a second.
        const at = dial.second
        wait(200)
        verify(dial.second === at || dial.second - at >= .9, `${dial.second - at}`)
        Appearance.motion = true
        tryVerify(() => Theme.motionEnabled)
        const from = dial.second
        tryVerify(() => dial.second !== from && dial.second % 1 !== 0, 500)
        // What nobody sees does not work.
        page.running = false
        const last = dial.second
        wait(200)
        compare(dial.second, last)
    }

    // --- The stopwatch ---

    // R8.
    function test_stopwatch() {
        press("Cronômetro")
        compare(texts().slice(0, 1), ["00:00,00"])
        verify(!named("Zerar").enabled)
        press("Iniciar")
        wait(120)
        press("Volta")
        wait(400)
        press("Volta")
        wait(40)
        press("Volta Parar")
        const rows = descendants(shownPage(), item => item.entry !== undefined).sort((a, b) => a.y - b.y)
        compare(rows.map(row => row.entry.number), [3, 2, 1])
        compare(rows.map(row => row.entry.slowest), [false, true, false])
        compare(rows.map(row => row.entry.fastest), [true, false, false])
        verify(reader.read(rows[1]).name.endsWith(", a mais lenta"), reader.read(rows[1]).name)
        compare(descendants(rows[0], item => item instanceof Label)[1].color, Theme.accentColor("mata"))
        const stopped = texts()[0]
        verify(Stopwatch.time() >= 560)
        wait(80)
        compare(texts()[0], stopped)
        // The page is another one, and the time goes on.
        press("Continuar Horário")
        const time = Stopwatch.time()
        wait(60)
        press("Cronômetro")
        verify(Stopwatch.time() > time)
        press("Parar Zerar")
        compare(texts(), ["00:00,00", "Zerar", "Iniciar"])
    }
    function test_manyLaps() {
        const laps = []
        for (let i = 40; i > 0; --i) {
            laps.push(i * 1000)
        }
        otherProgram.store("Stopwatch", { Kept: 40500, Laps: laps.join(" ") })
        press("Cronômetro")
        tryVerify(() => texts().includes("Volta 40"))
        const [list] = descendants(shownPage(), item => item instanceof ListView)
        keyClick(Qt.Key_Tab)
        keyClick(Qt.Key_Tab)
        keyClick(Qt.Key_Tab)
        verify(list.activeFocus)
        for (let i = 0; i < 60; ++i) {
            keyClick(Qt.Key_Down)
        }
        settle()
        compare(list.contentY, list.contentHeight - list.height)
        verify(texts().includes("Volta 1"))
    }

    // --- The timer ---

    function test_timer() {
        press("Temporizador")
        compare(texts().slice(0, 2), ["05:00", "pronto"])
        verify(reader.read(named("5 min")).checked)
        press("Somar_um_minuto Somar_um_minuto Tirar_um_minuto")
        compare(texts()[0], "06:00")
        verify(!reader.read(named("5 min")).checked)
        press("45_min")
        compare(texts()[0], "45:00")
        press("Iniciar")
        verify(Countdown.running)
        verify(!texts().includes("45 min"))
        tryVerify(() => texts()[0] === "44:59", 1500)
        const end = new Date(Date.now() + 45 * 60000 - 1000)
        const until = `até ${String(end.getHours()).padStart(2, "0")}:${String(end.getMinutes()).padStart(2, "0")}`
        verify(texts()[1].startsWith("até "), `${texts()[1]}, ${until}`)
        press("Pausar")
        compare(texts()[1], "pausado")
        verify(named("Continuar").enabled)
        press("Continuar")
        compare(texts()[1].slice(0, 4), "até ")
        press("Zerar")
        compare(texts().slice(0, 2), ["45:00", "pronto"])
        press("1_min")
        press("Tirar_um_minuto")
        compare(texts()[0], "01:00")
    }
    // R5: when the session tells it, the window only shows it.
    function test_ended() {
        press("Temporizador")
        otherProgram.store("Timer", { Total: 60, Left: 0, Started: "" })
        tryVerify(() => texts()[0] === "00:00")
        compare(texts()[1], "terminou")
        press("Iniciar")
        tryVerify(() => texts()[0] === "00:59", 1500)
        // Outside of a session of Orla nobody tells it, and the window does.
        otherProgram.store("Timer", { Total: 60, Left: 0 })
        tryVerify(() => texts()[0] === "00:00")
        compare(message(), "")
        tryVerify(() => !Countdown.running, 11000)
        compare(message(), "Tempo esgotado")
    }

    // --- By keyboard and to assistive programs ---

    // R9.
    function test_keyboard() {
        keyClick(Qt.Key_Tab)
        compare(focused(), "Adicionar cidade")
        keyClick(Qt.Key_Backtab, Qt.ShiftModifier)
        compare(focused(), "Horário")
        keyClick(Qt.Key_Right)
        compare(app.page, 1)
        compare(focused(), "Cronômetro")
        keyClick(Qt.Key_Tab)
        compare(focused(), "Iniciar")
        keyClick(Qt.Key_Space)
        verify(Stopwatch.running)
        keyClick(Qt.Key_Backtab, Qt.ShiftModifier)
        compare(focused(), "Volta")
        keyClick(Qt.Key_Return)
        compare(Stopwatch.laps.rowCount(), 1)
        keyClick(Qt.Key_Backtab, Qt.ShiftModifier)
        keyClick(Qt.Key_Right)
        compare(app.page, 2)
        const read = []
        for (let i = 0; i < 9; ++i) {
            keyClick(Qt.Key_Tab)
            read.push(focused())
        }
        compare(read, ["Tirar um minuto", "1 min", "5 min", "10 min", "25 min", "45 min", "Somar um minuto", "Zerar", "Iniciar"])
        keyClick(Qt.Key_Return)
        verify(Countdown.running)
        compare(focused(), "Pausar")
        wait(20)
        keyClick(Qt.Key_Space)
        compare(focused(), "Continuar")
    }
    function test_isRead() {
        const read = () => descendants(app.contentItem, child => {
            const one = reader.read(child)
            return one.name && !one.invisible && one.role !== "Client" && !child.Accessible.ignored
        }).map(child => reader.read(child)).map(one => `${one.role}: ${one.name}`)
        const moment = new Date(2026, 11, 22, 9, 41, 41)
        shownPage().clock.setNow(moment)
        app.world.setNow(moment)
        settle()
        const lines = read()
        compare(lines.slice(0, 4), ["PageTabList: Relógio", "PageTab: Horário", "PageTab: Cronômetro", "PageTab: Temporizador"])
        for (const line of ["Graphic: 09:41:41", "Heading: Outras cidades", "Button: Adicionar cidade", "List: Outras cidades",
            "ListItem: Lisboa, 12:41, +3 h", "Button: Remover Lisboa"]) {
            verify(lines.includes(line), `no "${line}" in ${lines}`)
        }
        verify(reader.read(named("Horário")).selected)
        verify(reader.activate(named("Temporizador")))
        settle()
        verify(read().includes("StaticText: Faltam 5 minutos"), `${read()}`)
        verify(reader.activate(named("10 min")))
        settle()
        verify(read().includes("StaticText: Faltam 10 minutos"), `${read()}`)
    }

    function test_sizes_data() {
        const rows = []
        for (const [width, height] of [[360, 420], [580, 540], [1300, 860]]) {
            for (const scale of [85, 100, 135]) {
                rows.push({ tag: `${width}x${height} ${scale}%`, width: width, height: height, scale: scale })
            }
        }
        return rows
    }
    function test_sizes({ width, height, scale }) {
        Appearance.textScale = scale
        otherProgram.store("Stopwatch", { Kept: 3723050, Laps: "3700000 200000 100000" })
        otherProgram.store("Timer", { Total: 86340, Left: 86340000 })
        otherProgram.store("Clock", { Cities: "Antarctica/DumontDUrville Asia/Kathmandu America/Noronha Asia/Tokyo" })
        tryCompare(app.world, "count", 4)
        resize(width, height)
        for (let page = 0; page < 3; ++page) {
            app.page = page
            settle()
            const [tabs] = all(SegmentedControl)
            verify(place(tabs)[0] >= 6 && place(tabs)[0] + tabs.width <= width - 5, `tabs: ${place(tabs)}`)
            const area = shownPage()
            for (const label of descendants(area, item => item instanceof Label)) {
                // Only the name of a city in a narrow window may be cut.
                verify(!label.truncated || label.parent.parent instanceof CityRow, `"${label.text}" is cut`)
                const at = label.mapToItem(area, 0, 0)
                verify(at.x >= -1 && at.x + label.width <= area.width + 1, `"${label.text}" at ${at.x}, ${label.width} of ${area.width}`)
            }
            for (const button of descendants(area, item => item.clicked !== undefined && item.text !== undefined)) {
                const at = button.mapToItem(area, 0, 0)
                verify(at.x >= 0 && at.x + button.width <= area.width, `"${button.text}" at ${at.x}`)
                verify(button.width >= 24 && button.height >= 24, button.text)
            }
        }
    }
    function test_colors_data() {
        return [{ tag: "light" }, { tag: "dark" }, { tag: "contrast" }]
    }
    function test_colors({ tag }) {
        Appearance.theme = tag === "dark" ? "dark" : "light"
        Appearance.highContrast = tag === "contrast"
        otherProgram.store("Stopwatch", { Kept: 9000, Laps: "8000 5000 1000" })
        for (let page = 0; page < 3; ++page) {
            app.page = page
            settle()
            for (const label of descendants(shownPage(), item => item instanceof Label)) {
                if (!(label.parent.parent.parent instanceof Button)) {
                    tryVerify(() => contrast(label.color, Theme.sheet) >= 4.5, 1000, label.text)
                }
            }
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
