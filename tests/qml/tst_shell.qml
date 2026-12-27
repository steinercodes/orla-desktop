import QtQuick
import QtTest
import Orla
import Orla.Services
import Orla.Settings
import Orla.Shell

// Spec 0012, R13 and R14: the parts of the shell with invented contents, by keyboard, as an assistive program reads
// them, and with every size of text. In Portuguese, which is what a person sees.
TestCase {
    id: suite

    name: "Shell"
    when: windowShown
    width: 1440
    height: 900
    visible: true

    Component { id: spyType; SignalSpy {} }
    Component { id: barType
        BarContent {
            width: suite.width
            height: 95
            metrics: samples.layout("ilhas")
            desktops: samples.desktops
            desktopCount: 2
            currentDesktop: "1"
            applicationName: "Alacritty"
            time: "09:41"
            date: "ter, 22 de dez"
            stateSymbols: ["vol"]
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
    Component { id: menuType; MenuContent { width: implicitWidth; height: implicitHeight } }
    Component { id: launcherType
        LauncherContent {
            width: implicitWidth
            height: implicitHeight
            favorites: samples.favorites
            applications: samples.search(search)
        }
    }
    Component { id: rotationType; WallpaperRotation { minute: 8 } }
    Component { id: clockType; ClockContent { time: "09:41"; weekday: "Terça-feira"; date: "22 de dezembro de 2026" } }

    Component { id: performanceType
        PerformanceContent {
            processor: 23
            memory: 41
            graphics: 5
            temperatures: [samples.temperature("processor", 47), samples.temperature("graphics", 39), samples.temperature("disc", 33)]
        }
    }
    Component { id: widgetsType
        WidgetsContent {
            width: 300
            height: suite.height
            metrics: samples.layout("ilhas")
            time: "09:41"
            weekday: "Terça-feira"
            date: "22 de dezembro de 2026"
            showsPerformance: true
        }
    }

    Component { id: welcomeType
        WelcomeContent {
            width: suite.width
            height: suite.height
        }
    }

    function init() {
        Theme.motionRequested = false
        mouseMove(suite, width / 2, height / 2)
    }
    function cleanup() {
        Theme.textScale = 100
        Theme.motionRequested = false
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
    // What an assistive program finds below an item, in its order: ["Role: name"].
    function outline(item) {
        return descendants(item, child => {
            const read = reader.read(child)
            return read.name && !read.invisible && read.role !== "Client" && !child.Accessible.ignored
        }).map(child => reader.read(child)).map(read => `${read.role}: ${read.name}`)
    }

    // An application may be called anything, and the time is always there.
    function test_longNameInTheBar_data() {
        return [{ tag: "usual", scale: 100, width: 1440, menus: true }, { tag: "large text", scale: 135, width: 1280, menus: true },
            { tag: "without menus", scale: 135, width: 1280, menus: false }]
    }
    function test_longNameInTheBar(data) {
        Theme.textScale = data.scale
        const name = "Um aplicativo com um nome que ninguém escreveria inteiro em uma barra, mas que existe e tem uma janela aberta"
        const bar = make(barType, { width: data.width, showsMenus: data.menus, applicationName: name })
        const [left, middle] = bar.areas
        fuzzyCompare(middle.x - left.right, Theme.barMargin, 1)
        compare(outline(bar)[1], "ButtonMenu: " + name)
        // A short one has the room that it needs, and no more.
        bar.applicationName = "Alacritty"
        waitForRendering(bar)
        verify(bar.areas[0].right < left.right - 100)
        verify(!descendants(bar, item => item instanceof Label && item.text === "Alacritty")[0].truncated)
    }
    function test_barIsReadAndUsedByKeyboard() {
        const bar = make(barType)
        compare(reader.read(bar).role, "ToolBar")
        compare(outline(bar), ["ButtonMenu: Menu do Orla", "ButtonMenu: Alacritty", "ButtonMenu: Ir", "ButtonMenu: Janela",
            "ButtonMenu: Calendário e avisos", "Grouping: Áreas de trabalho", "RadioButton: One", "RadioButton: Two",
            "Button: Visão geral das janelas", "ButtonMenu: Ajustes rápidos", "ButtonMenu: Sessão e energia"])
        compare(reader.read(bar.calendarButton).description, "ter, 22 de dez, 09:41")
        const menus = spyOn(bar, "menuRequested")
        const desktops = spyOn(bar, "desktopChosen")
        bar.focusFirst()
        const kinds = ["system", "application", "go", "window"]
        for (const kind of kinds) {
            keyClick(Qt.Key_Return)
            compare(menus.signalArguments[menus.count - 1][0], kind)
            keyClick(Qt.Key_Right)
        }
        verify(focused().visualFocus)
        verify(reader.read(focused()).focused)
        const calendars = spyOn(bar, "calendarRequested")
        keyClick(Qt.Key_Return)
        compare(calendars.signalArguments[0][0], bar.calendarButton)
        // It also says how many notices nobody read, and whether they arrive in silence.
        bar.unread = 2
        bar.quiet = true
        compare(reader.read(focused()).description, "ter, 22 de dez, 09:41. 2 avisos não lidos. O modo Não perturbe está ligado.")
        keyClick(Qt.Key_Right)
        keyClick(Qt.Key_Right)
        compare(reader.read(focused()).name, "Two")
        verify(!reader.read(focused()).checked)
        keyClick(Qt.Key_Space)
        compare(desktops.signalArguments[0][0], "2")
        // Only the compositor decides which one is current.
        verify(!reader.read(focused()).checked)
        bar.currentDesktop = "2"
        verify(reader.read(focused()).checked)
        keyClick(Qt.Key_Right)
        const overviews = spyOn(bar, "overviewRequested")
        keyClick(Qt.Key_Return)
        compare(overviews.count, 1)
        keyClick(Qt.Key_Right)
        const panels = spyOn(bar, "quickRequested")
        keyClick(Qt.Key_Return)
        compare(panels.count, 1)
        compare(panels.signalArguments[0][0], bar.stateButton)
        keyClick(Qt.Key_Right)
        keyClick(Qt.Key_Return)
        compare(menus.signalArguments[menus.count - 1][0], "session")
        // Around, to the first one.
        keyClick(Qt.Key_Right)
        compare(reader.read(focused()).name, "Menu do Orla")
    }

    // Spec 0039.
    function test_performanceIsRead() {
        const widget = make(performanceType)
        compare(reader.read(widget).name, "Desempenho. CPU 23%. Memória 41%. GPU 5%. CPU a 47 graus. GPU a 39 graus. Disco a 33 graus")
        const shown = () => descendants(widget, item => item instanceof Label && item.text !== "").map(label => label.text)
        compare(shown(), ["Desempenho", "CPU", "23%", "Memória", "41%", "GPU", "5%", "CPU 47°", "GPU 39°", "Disco 33°"])
        // Without a card and without sensors there is nothing in their place.
        const high = widget.implicitHeight
        widget.graphics = -1
        widget.temperatures = []
        waitForRendering(widget)
        compare(shown(), ["Desempenho", "CPU", "23%", "Memória", "41%"])
        verify(widget.implicitHeight < high - 40)
        compare(reader.read(widget).name, "Desempenho. CPU 23%. Memória 41%")
    }
    function test_performanceFitsItsWidth_data() {
        return [85, 100, 135].map(scale => ({ tag: `${scale}%`, scale: scale }))
    }
    function test_performanceFitsItsWidth(data) {
        Theme.textScale = data.scale
        const widget = make(performanceType, { processor: 100, memory: 100, graphics: 100,
            temperatures: [samples.temperature("processor", 100), samples.temperature("graphics", 100), samples.temperature("board", 100)] })
        for (const label of descendants(widget, item => item instanceof Label)) {
            const at = label.mapToItem(widget, 0, 0)
            verify(!label.truncated, label.text)
            verify(at.x >= Theme.widgetPadding - 1 && at.x + label.width <= widget.width - Theme.widgetPadding + 1, label.text)
            verify(at.y + label.height <= widget.height - Theme.widgetVerticalPadding + 1, label.text)
        }
    }
    function test_widgetsAreTakenAway() {
        const widgets = make(widgetsType)
        const removed = spyOn(widgets, "removed")
        const menus = spyOn(widgets, "menuRequested")
        const names = ["clock", "agenda", "performance"]
        compare(widgets.areas.length, names.length)
        compare(widgets.touched.length, 2 * names.length)
        const titles = ["Relógio", "A seguir", "Desempenho"]
        const buttons = descendants(widgets, item => item instanceof RoundButton)
        compare(buttons.map(button => reader.read(button).name), titles.map(title => `Remover ${title} da área de trabalho`))
        for (const [i, area] of widgets.areas.entries()) {
            verify(!buttons[i].seen)
            mouseMove(widgets, area.x + 60, area.y + 30)
            tryCompare(buttons[i], "seen", true)
            compare(buttons.filter(button => button.seen).length, 1)
            mouseClick(widgets, area.x + 60, area.y + 30, Qt.RightButton)
            compare(menus.count, i + 1)
            compare(menus.signalArguments[i][0], names[i])
            compare(menus.signalArguments[i][1], Qt.point(area.x + 60, area.y + 30))
            mouseClick(buttons[i])
            compare(removed.count, i + 1)
            compare(removed.signalArguments[i][0], names[i])
        }
        // What is not there has no button.
        widgets.showsAgenda = false
        waitForRendering(widgets)
        compare(widgets.touched.length, 4)
        // A click in the rest of it still opens the application.
        const clocks = spyOn(widgets, "clockRequested")
        mouseClick(widgets, widgets.areas[0].x + 60, widgets.areas[0].y + 60)
        compare(clocks.count, 1)
        compare(removed.count, 3)
    }
    function test_performanceGivesItsPlace() {
        const widgets = make(widgetsType)
        compare(widgets.areas.length, 3)
        widgets.room = widgets.areas[2].bottom
        compare(widgets.areas.length, 2)
        widgets.showsAgenda = false
        compare(widgets.areas.length, 2)
    }

    // Spec 0040: every step has a name, and the button to go on has the keyboard.
    function test_welcomeByKeyboard() {
        const welcome = make(welcomeType, { offersSounds: true })
        const finished = spyOn(welcome, "finished")
        const closed = spyOn(welcome, "closed")
        compare(reader.read(focused()).name, "Começar")
        verify(outline(welcome).includes("Heading: Boas-vindas ao Orla"), outline(welcome).join("\n"))
        const titles = ["Como você quer aparecer?", "Dia ou noite?", "Onde fica cada coisa?", "Que paisagem você quer ver?", "Está bom de ver?",
            "Quer ouvir o Orla?", "Quatro gestos para lembrar"]
        for (const [index, title] of titles.entries()) {
            keyClick(Qt.Key_Return)
            tryVerify(() => outline(welcome).includes(`Heading: ${title}`), 5000, title)
            tryVerify(() => reader.read(focused()).description === title, 5000, title)
            const lines = outline(welcome)
            compare(lines.filter(line => line.startsWith("Heading: ")).length, 1)
            verify(lines.includes(`StaticText: Passo ${index + 1} de 7`), lines.join("\n"))
            compare(reader.read(focused()).name, index < 6 ? "Continuar" : "Concluir")
        }
        // Back, and on again.
        keyClick(Qt.Key_Escape)
        tryVerify(() => outline(welcome).includes("Heading: Quer ouvir o Orla?"))
        keyClick(Qt.Key_Return)
        keyClick(Qt.Key_Return)
        tryVerify(() => reader.read(focused()).name === "Entrar no Orla")
        compare(finished.count, 0)
        keyClick(Qt.Key_Return)
        compare(finished.count, 1)
        compare(closed.count, 1)
        verify(!welcome.take("launch"))
    }
    // The one of the sounds only exists when there is something to hear them with.
    function test_welcomeWithSounds() {
        const welcome = make(welcomeType, { offersSounds: true })
        welcome.current = "sounds"
        tryVerify(() => outline(welcome).includes("Heading: Quer ouvir o Orla?"))
        const lines = outline(welcome)
        for (const line of ["Switch: Tocar sons", "Grouping: Timbre", "Grouping: Escutar", "Button: Chega um aviso", "Button: Senha errada no bloqueio"]) {
            verify(lines.includes(line), `${line} in ${lines.join(", ")}`)
        }
        const option = descendants(welcome, item => item instanceof Switch).find(item => item.text === "Tocar sons")
        verify(Sound.effects)
        mouseClick(option)
        verify(!Sound.effects)
        mouseClick(option)
        verify(Sound.effects)
        // It stays while the person is in it.
        welcome.offersSounds = false
        compare([welcome.current, welcome.steps.length], ["sounds", 7])
        welcome.go(1)
        compare([welcome.current, welcome.steps.length], ["moves", 6])
        welcome.go(-1)
        compare(welcome.current, "comfort")
    }
    // The step of the network only exists without a cable, and stays while the person is in it.
    function test_welcomeWithNetwork() {
        const welcome = make(welcomeType, { offersNetwork: true, offersSounds: false })
        compare(welcome.steps.length, 7)
        welcome.current = "network"
        welcome.offersNetwork = false
        compare(welcome.steps.length, 7)
        welcome.go(1)
        compare(welcome.current, "moves")
        compare(welcome.steps.length, 6)
        welcome.go(-1)
        compare(welcome.current, "comfort")
    }
    // The keys of the session teach here, and open nothing.
    function test_welcomeTakesTheKeys() {
        const welcome = make(welcomeType)
        verify(welcome.take("launch"))
        verify(welcome.triedMenu)
        verify(!welcome.triedOverview)
        verify(welcome.take("overview"))
        verify(welcome.triedOverview)
        verify(!welcome.take("volUp"))
        verify(!welcome.take("shot"))
    }
    function test_welcomeFits_data() {
        const rows = []
        for (const scale of [85, 100, 135]) {
            for (const size of [[1440, 900], [1280, 720], [1024, 768]]) {
                rows.push({ tag: `${size[0]}x${size[1]} ${scale}`, scale: scale, size: size })
            }
        }
        return rows
    }
    function test_welcomeFits(data) {
        Theme.textScale = data.scale
        const welcome = make(welcomeType, { width: data.size[0], height: data.size[1], offersNetwork: true, offersSounds: true })
        for (const step of ["hello", ...welcome.steps, "ready"]) {
            welcome.current = step
            tryVerify(() => !welcome.inPanel || welcome.panelTitle !== "", 5000, step)
            wait(20)
            for (const label of descendants(welcome, item => item instanceof Text)) {
                verify(!label.truncated, `"${label.text}" is cut in ${step}`)
                verify(label.width >= Math.floor(label.contentWidth), `"${label.text}" is wider than its place in ${step}`)
                const place = label.mapToItem(welcome, Qt.rect(0, 0, label.width, label.height))
                verify(place.x >= 0 && place.right <= welcome.width + .5, `"${label.text}" is outside in ${step}`)
            }
            // The words and the buttons of the first and of the last page do not meet.
            if (!welcome.inPanel) {
                const [button] = descendants(welcome, item => item instanceof WelcomeButton)
                const [note] = descendants(welcome, item => item instanceof Text && item.text.includes("\n"))
                verify(button.mapToItem(welcome, 0, button.height).y <= welcome.height)
                verify(note.mapToItem(welcome, 0, note.height).y <= button.mapToItem(welcome, 0, 0).y, step)
            }
        }
    }

    function test_dockIsReadAndUsedByKeyboard() {
        const dock = make(dockType)
        compare(reader.read(dock).role, "ToolBar")
        compare(outline(dock), ["Button: Menu de aplicativos", "Button: Firefox", "Button: Alacritty", "Button: Lixeira"])
        const used = spyOn(dock, "used")
        const menus = spyOn(dock, "entryMenuRequested")
        dock.focusFirst()
        keyClick(Qt.Key_Right)
        compare(reader.read(focused()).description, "")
        keyClick(Qt.Key_Right)
        compare(reader.read(focused()).description, "Em uso")
        keyClick(Qt.Key_Return)
        compare(used.signalArguments[0][0].name, "Alacritty")
        keyClick(Qt.Key_Menu)
        compare(menus.count, 1)
        keyClick(Qt.Key_Left)
        compare(reader.read(focused()).name, "Firefox")
        verify(reader.activate(focused()))
        compare(used.signalArguments[1][0].name, "Firefox")
    }

    function test_dockWithThePointer() {
        const dock = make(dockType)
        dock.magnifies = false
        const used = spyOn(dock, "used")
        const menus = spyOn(dock, "entryMenuRequested")
        const moved = spyOn(dock, "pinMoved")
        const [, browser, terminal] = dock.items()
        for (let i = 1; i <= 2; ++i) {
            mouseClick(browser, 20, 20, Qt.RightButton)
            compare(menus.count, i)
            mouseClick(browser)
            compare(used.count, i)
        }
        compare(menus.signalArguments[0][0].name, "Firefox")
        // Less than a drag is a click, and a drag is none.
        mousePress(browser, 20, 20)
        mouseMove(browser, 26, 20)
        mouseRelease(browser, 26, 20)
        compare(used.count, 3)
        compare(moved.count, 0)
        const wanted = terminal.mapToItem(dock, terminal.width - 5, 20), start = browser.mapToItem(dock, 20, 20)
        mousePress(dock, start.x, start.y)
        for (let step = 1; step <= 8; ++step) {
            mouseMove(dock, start.x + (wanted.x - start.x) * step / 8, start.y)
        }
        verify(dock.dragging)
        compare(moved.signalArguments[0][0], "browser")
        compare(moved.signalArguments[0][1], "")
        mouseRelease(dock, wanted.x, wanted.y)
        verify(!dock.dragging)
        compare(used.count, 3)
        // It goes on working after that.
        mouseClick(terminal, 20, 20, Qt.RightButton)
        compare(menus.count, 3)
    }

    // The tip of an item: the text in it that is read by nobody.
    function tipOf(item) {
        for (const one of item.children) {
            for (const inner of one.children) {
                if (inner.text === item.text && inner.elide === Text.ElideRight && one.radius === Theme.tipRadius) {
                    return one
                }
            }
        }
        return null
    }
    function test_dockKnowsTheWidestName() {
        for (const scale of [100, 135]) {
            Appearance.textScale = scale
            const dock = make(dockType, { metrics: samples.verticalDock("float", 50), width: 400, height: 700 })
            const widths = dock.items().map(item => tipOf(item).width)
            tryVerify(() => dock.widestTip === Math.max(...widths), 1000, String(scale))
            compare(widths.length, 4)
            verify(dock.items().every(item => !tipOf(item).children.some(one => one.truncated)))
            // A title may be longer than the monitor.
            dock.tipLimit = 60
            tryCompare(dock, "widestTip", 60)
            verify(tipOf(dock.items()[0]).children.some(one => one.truncated))
        }
    }
    function test_namesStayOnTheMonitor() {
        Appearance.textScale = 135
        const dock = make(dockType, { width: 280 })
        for (const item of dock.items()) {
            const tip = tipOf(item)
            const left = tip.mapToItem(dock, 0, 0).x
            verify(left >= Theme.dockMargin - 1 && left + tip.width <= dock.width - Theme.dockMargin + 1, `${item.text}: ${left}, ${tip.width}`)
        }
    }

    function test_dockGrowsOnlyWithMotionAllowedByItsSetting() {
        const dock = make(dockType)
        const width = dock.area.width
        const item = dock.items()[1]
        const center = item.mapToItem(dock, item.width / 2, item.height / 2)
        mouseMove(dock, center.x, center.y)
        tryVerify(() => dock.area.width > width + 10)
        mouseMove(suite, 10, 10)
        tryCompare(dock.area, "width", width)
        dock.magnifies = false
        mouseMove(dock, center.x, center.y)
        wait(50)
        compare(dock.area.width, width)
    }

    function test_menuMovesOverWhatCannotBeUsed() {
        const chosen = []
        const line = (label, more) => Object.assign({ label: label, symbol: "x", run: () => chosen.push(label) }, more)
        const menu = make(menuType, { items: [line("off", { disabled: true }), line("first"), { separator: true },
            line("on", { checked: true }), line("last", { danger: true })] })
        compare(reader.read(menu).role, "PopupMenu")
        compare(outline(menu), ["MenuItem: off", "MenuItem: first", "CheckBox: on", "MenuItem: last"])
        verify(menu.width >= Theme.menuMinimumWidth && menu.width <= Theme.menuMaximumWidth)
        menu.moveTo(false)
        const names = []
        for (const key of [Qt.Key_Down, Qt.Key_Down, Qt.Key_Down, Qt.Key_Up, Qt.Key_Home, Qt.Key_End, Qt.Key_Tab, Qt.Key_Backtab]) {
            names.push(reader.read(focused()).name)
            keyClick(key)
        }
        names.push(reader.read(focused()).name)
        compare(names, ["first", "on", "last", "first", "last", "first", "last", "first", "last"])
        menu.chosen.connect(item => item.run())
        keyClick(Qt.Key_Return)
        keyClick(Qt.Key_Up)
        verify(reader.read(focused()).checked)
        keyClick(Qt.Key_Space)
        compare(chosen, ["last", "on"])
    }
    // Spec 0043: a line with a menu of its own asks for it, and is not chosen.
    function test_menuInsideOfAnother() {
        const menu = make(menuType, { items: [{ label: "first", symbol: "x" }, { separator: true }, { label: "more", symbol: "help", items: [{ label: "inside" }] }] })
        const chosen = spyOn(menu, "chosen")
        const asked = spyOn(menu, "branchRequested")
        const marked = spyOn(menu, "marked")
        compare(outline(menu), ["MenuItem: first", "ButtonMenu: more"])
        menu.moveTo(true)
        compare(Array.from(marked.signalArguments[marked.count - 1]), [2, true])
        keyClick(Qt.Key_Right)
        keyClick(Qt.Key_Return)
        compare(asked.signalArguments.map(all => Array.from(all)), [[2, true], [2, true]])
        // The other lines have nothing at their side.
        keyClick(Qt.Key_Up)
        keyClick(Qt.Key_Right)
        compare(asked.count, 2)
        const line = menu.placeOf(2)
        mouseClick(menu, line.x + 40, line.y + line.height / 2)
        compare(Array.from(asked.signalArguments[2]), [2, false])
        compare(chosen.count, 0)
        // While the other one is open, its line stays lit.
        menu.openBranch = 2
        menu.moveTo(false)
        const lit = descendants(menu, item => item instanceof MenuItemButton).filter(item => item.lit).map(item => item.text)
        compare(lit, ["first", "more"])
    }

    // The menu opens by the keyboard under a pointer that somebody left there.
    function test_restingPointerDoesNotMark() {
        const third = Theme.menuPadding + 2.5 * Theme.menuItemHeight
        mouseMove(suite, 40, third)
        const menu = make(menuType, { items: ["first", "second", "third"].map(label => ({ label: label, symbol: "x" })) })
        menu.moveTo(false)
        mouseMove(suite, 40, third)
        wait(50)
        compare(reader.read(focused()).name, "first")
        keyClick(Qt.Key_Down)
        mouseMove(suite, 40, third)
        compare(reader.read(focused()).name, "second")
        mouseMove(suite, 41, third)
        tryVerify(() => reader.read(focused()).name === "third")
        // Opened with the pointer, it marks what is under it.
        menu.clearMark()
        mouseMove(suite, 41, third - Theme.menuItemHeight)
        tryVerify(() => reader.read(focused()).name === "second")
    }

    function test_launcherSearchesAndOpens() {
        const launcher = make(launcherType)
        compare(reader.read(launcher).role, "Dialog")
        const opened = spyOn(launcher, "opened")
        launcher.reset()
        compare(reader.read(focused()).role, "EditableText")
        verify(reader.read(focused()).name !== "")
        const headings = () => descendants(launcher, item => reader.read(item).role === "Heading").map(item => item.text)
        compare(headings(), ["Favoritos", "Todos os aplicativos"])
        // The account is after the applications, before the settings.
        const buttons = outline(launcher).filter(line => line.startsWith("Button: "))
        const account = buttons.findIndex(line => line === `Button: Contas: ${OwnAccount.name}`)
        verify(account > 0)
        compare(buttons[account + 1], "Button: Configurações")
        keyClick(Qt.Key_Return)
        compare(opened.count, 0)
        // Down to the favorites, then to the list, and back to the field.
        keyClick(Qt.Key_Down)
        compare(reader.read(focused()).name, "Firefox")
        keyClick(Qt.Key_Right)
        compare(reader.read(focused()).name, "Alacritty")
        keyClick(Qt.Key_Down)
        compare(reader.read(focused()).name, "Application 2")
        for (let i = 0; i < 5; ++i) {
            keyClick(Qt.Key_Down)
        }
        compare(reader.read(focused()).name, "Application 37")
        const place = focused().mapToItem(launcher, 0, 0).y
        verify(place > 0 && place + focused().height < launcher.height)
        keyClick(Qt.Key_Return)
        compare(opened.signalArguments[0][0].name, "Application 37")
        compare(launcher.outcome, "")
        // It closes. A screen reader would follow the focus into a window that is gone.
        const last = focused()
        launcher.away = true
        compare(focused(), last)
        launcher.reset()
        launcher.away = false
        compare(reader.read(focused()).role, "EditableText")
        for (const letter of "application 12") {
            keyClick(letter)
        }
        compare(launcher.search, "application 12")
        compare(headings(), ["Aplicativos"])
        compare(launcher.outcome, "Enter abre Application 12")
        keyClick(Qt.Key_Return)
        compare(opened.signalArguments[1][0].name, "Application 12")
        keyClick("z")
        compare(outline(launcher).filter(line => line.startsWith("AlertMessage")), ["AlertMessage: Nada encontrado"])
        compare(launcher.outcome, "Nada encontrado")
        keyClick(Qt.Key_Return)
        compare(opened.count, 2)
        // It closes at once, although there is a text.
        keyClick(Qt.Key_Escape)
        compare(launcher.search, "application 12z")
        launcher.away = true
        compare(launcher.search, "")
        compare(headings(), ["Favoritos", "Todos os aplicativos"])
    }

    function test_wallpapersTakeTurns() {
        const before = Desktop.wallpaper
        const rotation = createTemporaryObject(rotationType, suite, { minutes: 0 })
        wait(60)
        compare(Desktop.wallpaper, before)
        rotation.minutes = 15
        for (const next of ["dunas", "serra", "corrente", "salinas", "orla"]) {
            tryCompare(Desktop, "wallpaper", next)
        }
        rotation.minutes = 0
        compare(Wallpapers.names["salinas"], "Salinas")
    }
    function test_textFits_data() {
        const rows = []
        for (const scale of [85, 100, 135]) {
            for (const style of ["ilhas", "horizonte", "leme", "farol", "cais", "estibordo"]) {
                rows.push({ tag: `${style} ${scale}`, scale: scale, style: style })
            }
        }
        return rows
    }
    // Only the names that come from applications and windows may end with "…".
    function test_textFits(data) {
        Theme.textScale = data.scale
        const metrics = samples.layout(data.style)
        const parts = [make(clockType), make(launcherType), make(dockType, { metrics: metrics, height: 600 }),
            make(menuType, { items: [{ label: "Remover dos favoritos", symbol: "star" }, { label: "Mostrar em todas as áreas", checked: true }] })]
        parts[3].layOut() // As the window of the menus does.
        if (!metrics.joined) {
            parts.push(make(barType, { metrics: metrics }))
        }
        for (const part of parts) {
            for (const label of descendants(part, item => item instanceof Text)) {
                verify(!label.truncated || label.text.startsWith("Application "), `"${label.text}" is cut`)
                verify(label.width >= Math.floor(label.contentWidth), `"${label.text}" is wider than its place`)
            }
            // Nothing is outside of the surface that holds it.
            const areas = part.areas ?? (part.area ? [part.area] : [])
            for (const label of descendants(part, item => item instanceof Text && areas.length > 0)) {
                const place = label.mapToItem(part, Qt.rect(0, 0, label.width, label.height))
                verify(areas.some(area => place.x >= area.x && place.right <= area.right + .5
                    && place.y >= area.y - .5 && place.bottom <= area.bottom + .5), `"${label.text}" is outside: ${place} in ${areas}`)
            }
        }
    }

    function test_everyTimeFits_data() {
        const rows = []
        for (const scale of [85, 100, 135]) {
            for (const [time, short] of [["09:41", "09:41"], ["12:05 PM", "12:05 PM"], ["23:59:59", "23:59"], ["12:58:58 PM", "12:58 PM"]]) {
                rows.push({ tag: `${time} ${scale}`, scale: scale, time: time, short: short })
            }
        }
        return rows
    }
    // With seconds, with 12 hours and with large text, in the narrowest docks too, and in the clock on the desktop.
    function test_everyTimeFits(data) {
        Theme.textScale = data.scale
        const parts = [make(clockType, { time: data.short })]
        for (const style of ["float", "edge"]) {
            for (const size of [30, 50, 68]) {
                parts.push(make(dockType, { metrics: samples.verticalDock(style, size), width: 160, height: 900, y: 0, time: data.time }))
            }
        }
        for (const part of parts) {
            const area = part.area ?? Qt.rect(Theme.widgetPadding, 0, part.width - 2 * Theme.widgetPadding, part.height)
            for (const label of descendants(part, item => item instanceof Text && /\d/.test(item.text))) {
                const side = (label.width - label.contentWidth) / 2
                const place = label.mapToItem(part, label.horizontalAlignment === Text.AlignHCenter
                    ? Qt.rect(side, 0, label.contentWidth, label.contentHeight) : Qt.rect(0, 0, label.contentWidth, label.contentHeight))
                verify(place.x >= area.x && place.right <= area.right && place.y >= area.y && place.bottom <= area.bottom,
                    `"${label.text}" is outside: ${place} in ${area}`)
            }
        }
    }

    // While the session is open, from the settings.
    function test_dockChangesSides() {
        const all = dock => descendants(dock, () => true).map(item => {
            const place = item.mapToItem(dock, Qt.rect(0, 0, item.width, item.height))
            return [place.x, place.y, place.width, place.height].map(value => Math.round(value * 10) / 10).join(" ")
        })
        const layouts = [samples.layout("farol"), samples.verticalDock("float", 50), samples.layout("leme"), samples.layout("ilhas"),
            samples.verticalDock("edge", 30), samples.layout("horizonte"), samples.layout("estibordo"), samples.layout("farol")]
        const dock = make(dockType, { width: 700, height: 700 })
        for (const layout of layouts) {
            dock.metrics = layout
            const fresh = make(dockType, { width: 700, height: 700, metrics: layout })
            waitForRendering(dock)
            compare(all(dock), all(fresh), layout.dockPosition)
        }
    }

    function test_motionCanBeRemoved() {
        const dock = make(dockType, { metrics: samples.layout("farol") })
        const y = dock.area.y
        dock.hidden = true
        verify(dock.area.y > y + 60) // At once.
        dock.hidden = false
        compare(dock.area.y, y)
        Theme.motionRequested = true
        dock.hidden = true
        verify(dock.area.y < y + 5)
        tryVerify(() => dock.area.y > y + 60)
    }
}
