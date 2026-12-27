import QtQuick
import QtTest
import Orla
import Orla.Files
import Orla.Services
import Orla.Settings
import Orla.SettingsApp

// Spec 0014: the window of the settings with everything in it, by keyboard, as an assistive program reads it, and with
// every width and size of text. The applications and the shell are invented, and the preferences last as long as this.
TestCase {
    id: suite

    readonly property list<string> sections: ["home", "style", "look", "wall", "bar", "dock", "desks", "windows", "keys", "apps", "screen", "sound", "net", "bt",
        "power", "store", "notif", "user", "lock", "time", "priv", "access", "backup", "about"]
    // What has a page of its own in a section.
    readonly property var things: [{ tag: "net Orla-Casa", section: "net", thing: "4f726c612d43617361" },
        { tag: "bt fone", section: "bt", thing: "/org/bluez/hci0/dev_00_00_00_00_00_01" }]
    property var app: null
    property int choices: 0

    name: "Settings"
    when: windowShown
    width: 200
    height: 200
    visible: true

    Component { id: windowType; Main {} }
    Component { id: controlType; SettingControl {} }
    Component { id: spyType; SignalSpy {} }

    function initTestCase() {
        samples.startShell(2)
        app = windowType.createObject(null)
        verify(app)
        app.requestActivate()
        tryCompare(app, "active", true)
        tryCompare(Desks.list, "length", 2)
        tryVerify(() => isBack())
        tryVerify(() => Bluetooth.deviceList.length === 1)
        services.tell(["power", "battery", "discharging", "86", "200"])
        tryCompare(Battery, "minutes", 200)
    }
    function cleanupTestCase() {
        app.destroy()
    }
    function init() {
        failOnWarning(/.?/)
        Appearance.motion = false
        app.width = 990
        app.height = 640
        takeKeyboard()
    }
    function cleanup() {
        Appearance.textScale = 100
        samples.startShell(2)
        app.go("home", "")
    }

    // Here no compositor gives it back when another window goes away.
    function takeKeyboard() {
        app.requestActivate()
        tryCompare(app, "active", true)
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
        return app.activeFocusItem
    }
    function page() {
        return descendants(app.contentItem, item => item instanceof SectionPage || item instanceof SearchPage)[0]
    }
    function open(section, title = "", thing = "") {
        app.go(section, title, false, thing)
        tryCompare(app.contentItem, "width", app.width)
        waitForPolish(app)
        verify(page(), section)
        return page()
    }
    function rowsOf(place) {
        return descendants(place, item => item instanceof SettingRow)
    }
    function row(title) {
        const found = rowsOf(page()).find(item => item.title === title)
        verify(found, title)
        return found
    }
    function controlsOf(place) {
        return descendants(place, item => item instanceof SettingControl)
    }
    // The part of a control that takes the keyboard.
    function focusable(control) {
        return descendants(control, item => item.activeFocusOnTab)[0] ?? null
    }
    function focusOn(control) {
        const item = focusable(control)
        verify(item)
        item.forceActiveFocus(Qt.TabFocusReason)
        const place = item.mapToItem(page(), Qt.rect(0, 0, item.width, item.height))
        verify(place.y >= 0 && place.bottom <= page().height, `the page did not bring ${control.title} into view: ${place}`)
        return item
    }
    function type(text) {
        for (const letter of text) {
            keyClick(letter)
        }
    }
    function choices_data() {
        return [...sections.map(name => ({ tag: name, section: name, thing: "" })), ...things]
    }

    function test_everySectionOpens_data() { return choices_data() }
    function test_everySectionOpens(data) {
        const shown = open(data.section, "", data.thing)
        const headings = descendants(shown, item => item instanceof PageTitle)
        compare(headings.length, 1)
        verify(headings[0].title !== "")
        // Only one is there at a time, and it starts at the top.
        compare(descendants(app.contentItem, item => item instanceof SectionPage).length, 1)
        compare(shown.contentY, 0)
        for (const line of rowsOf(shown)) {
            verify(line.row.title !== "")
            verify(line.width > 0 && line.height > 0)
        }
    }

    // Everything that takes the keyboard has a role and a name of its own.
    function test_everythingHasAName_data() { return choices_data() }
    function test_everythingHasAName(data) {
        const shown = open(data.section, "", data.thing)
        const parts = descendants(shown, item => item.activeFocusOnTab && item.enabled)
        verify(parts.length > 0 || ["keys", "store", "priv", "about"].includes(data.tag), "nothing to use")
        const names = []
        for (const part of parts) {
            const read = reader.read(part)
            verify(read.name, `${part} has no name`)
            verify(!["NoRole", "Client", "StaticText"].includes(read.role), `${read.name} has the role ${read.role}`)
            names.push(`${read.role} ${read.name} ${read.description}`)
        }
        // The current option of a group is the one that Tab reaches, and it only has the name of the option.
        const unique = names.filter(name => !name.startsWith("RadioButton"))
        compare(unique.length, new Set(unique).size, unique.join("\n"))
    }

    // From the corner of the window, as tests/visual/make_settings_reference.py measured them in the prototype.
    function placeOf(item) {
        const place = item.mapToItem(app.contentItem, 0, 0)
        return { x: place.x + Theme.frameSide, y: place.y + Theme.frameTop, width: item.width, height: item.height }
    }
    function test_placesOfThePrototype_data() { return choices_data() }
    function test_placesOfThePrototype(data) {
        app.height = 634  // With the frame, 1000 x 680.
        open(data.section, "", data.thing)
        wait(50)  // The pictures, and what follows their size.
        const wanted = prototype[data.tag]
        const all = (type, place = page()) => descendants(place, item => item instanceof type)
        const different = []
        // Up to one pixel, and "wanted" is an x, a y, a width and a height.
        const check = (what, actual, [x, y, width, height], parts = "x y width height") => {
            const expected = { x: x, y: y, width: width, height: height, right: x + width, middle: y + height / 2 }
            const found = Object.assign({ right: actual.x + actual.width, middle: actual.y + actual.height / 2 }, actual)
            for (const part of parts.split(" ")) {
                if (Math.abs(found[part] - expected[part]) > 1) {
                    different.push(`${what}: ${part} is ${found[part].toFixed(2)} and not ${expected[part].toFixed(2)}`)
                }
            }
        }
        const side = descendants(app.contentItem, item => item instanceof SideBar)[0]
        check("the search", placeOf(all(SearchField, side)[0]), wanted.search)
        for (const item of all(SideItem, side)) {
            // Below these there are other sections, and the prototype scrolls to them. Each caption there has a part of a pixel,
            // which adds up to more than one after the fourth.
            const same = data.tag === "home" && !["Avisos", "Contas", "Tela de bloqueio", "Data e hora", "Arquivos e privacidade", "Acessibilidade", "Cópia e versões", "Sobre"].includes(item.text)
            check(`${item.text} in the list`, placeOf(item), wanted.entries[item.text], same ? undefined : "x width height")
        }
        check("the sheet", placeOf(all(ContentSheet, app.contentItem)[0]), wanted.sheet)
        const texts = all(Label)
        if (data.thing) {
            const [back] = all(Button)
            compare(back.text, data.section === "net" ? "Wi-Fi e rede" : "Bluetooth")
            check("the way back", placeOf(back), wanted.back)
            check("the title", placeOf(descendants(all(PageTitle)[0], item => item instanceof Label)[0]), wanted.title, "x middle")
        } else {
            check("the title", placeOf(texts[0]), wanted.title, "x middle")
            check("the note", placeOf(texts[1]), wanted.note, "x middle")
        }

        // Three themes in the place of four, which makes them larger and moves what is under them.
        const moved = data.tag === "look"
        const cards = all(ChoiceCard)
        compare(cards.length, wanted.cards.length - (moved ? 1 : 0))
        cards.forEach((card, i) => check(`card ${i + 1}`, placeOf(card), wanted.cards[i], moved ? "y" : undefined))
        if (wanted.preview && !moved) {
            check("the picture", placeOf(all(Miniature)[0] ?? all(RoundedClip)[0]), wanted.preview)
        }
        const groups = all(SettingsGroup)
        const head = all(SoundHead)[0] ?? all(StorageHead)[0]
        if (head instanceof StorageHead) {
            // The samples have one kind of file more than the prototype, in the same line.
            compare(head.parts.length, 4)
        }
        if (head) {
            check("the card at the top", placeOf(head), wanted.groups[0])
        }
        if (wanted.groups.length > 0) {
            check("the first group", placeOf(groups[0]), wanted.groups[head ? 1 : 0], moved ? "x width" : "x y width")
        }
        // The rows of both. Between them there may be some that only one of them has.
        const titles = Object.keys(wanted.rows)
        const own = { apps: ["Navegador", "Terminal"] }[data.tag] ?? []  // The default applications, and not where they are listed.
        let before = null
        let compared = 0
        for (const line of rowsOf(page())) {
            const expected = own.includes(line.title) ? null : wanted.rows[line.title === "Firefox" ? "Navegador" : line.title]
            if (expected) {
                const place = placeOf(line)
                ++compared
                check(line.title, place, expected.row, "x width height")
                if (before && titles.indexOf(line.title) === titles.indexOf(before.title) + 1) {
                    check(`${line.title} after ${before.title}`, { y: place.y - before.y }, [0, expected.row[1] - before.wanted, 0, 0], "y")
                }
                before = { title: line.title, y: place.y, wanted: expected.row[1] }
                const inside = ([x, y, width, height]) => [x, y - expected.row[1] + place.y, width, height]
                check(`the text of ${line.title}`, placeOf(all(Label, line)[0]), inside(expected.title), "x")
                const last = controlsOf(line).pop()
                if (last && expected.control) {
                    const control = last.children[0]
                    // Not those whose text is another one, and in Orla there is a third mode of energy.
                    const same = control.item instanceof Switch || control.item instanceof IconButton
                        || control.item instanceof SegmentedControl && line.title !== "Modo"
                    check(`the control of ${line.title}`, placeOf(control), inside(expected.control), same ? "x y width height" : "right middle")
                }
            }
        }
        verify(compared >= Math.min(1, titles.length))
        if (wanted.person) {
            const [card] = all(AccountHead)
            check("the card of the account", placeOf(card), wanted.person.card)
            const [face, ...choices] = all(AccountFace, card)
            check("the picture of the account", placeOf(face), wanted.person.face)
            const [name, note] = all(Label, card)
            check("the name of the account", placeOf(name), wanted.person.name, "x middle")
            check("how it enters", placeOf(note), wanted.person.note, "x middle")
            compare(choices.length, wanted.person.choices.length)
            choices.forEach((choice, i) => check(`picture ${i + 1}`, placeOf(choice), wanted.person.choices[i]))
        }
        if (data.tag === "look") {
            check("the first color", placeOf(all(Swatch)[0]), wanted.swatches[0], "x width height")
        }
        compare(different.join("\n"), "")
    }

    function test_tabGoesThroughThePage_data() { return choices_data() }
    function test_tabGoesThroughThePage(data) {
        const shown = open(data.section, "", data.thing)
        const wanted = descendants(shown, item => item.activeFocusOnTab && item.enabled)
        const side = descendants(app.contentItem, item => item instanceof SideBar)[0]
        side.focusSearch()
        const reached = []
        for (let i = 0; i < wanted.length + sections.length + 5; ++i) {
            keyClick(Qt.Key_Tab)
            const item = focused()
            if (shown.contains(item)) {
                verify(item.visualFocus ?? item.activeFocus, `${reader.read(item).name} does not show the focus`)
                const place = item.mapToItem(shown, Qt.rect(0, 0, item.width, item.height))
                verify(place.y >= -1 && place.y < shown.height, `${reader.read(item).name} is out of sight`)
                if (!reached.includes(item)) {
                    reached.push(item)
                }
            }
        }
        compare(reached.map(item => reader.read(item).name), wanted.map(item => reader.read(item).name))
    }

    function test_sectionsByKeyboard() {
        open("home")
        const side = descendants(app.contentItem, item => item instanceof SideBar)[0]
        const items = descendants(side, item => item instanceof SideItem)
        compare(items.length, sections.length)
        compare(items.map(item => reader.read(item).role), sections.map(() => "ListItem"))
        verify(reader.read(items[0]).selected)
        items[0].forceActiveFocus(Qt.TabFocusReason)
        keyClick(Qt.Key_Down)
        compare(app.section, "style")
        keyClick(Qt.Key_Up)
        keyClick(Qt.Key_Up)
        compare(app.section, "home")
        items[4].forceActiveFocus(Qt.TabFocusReason)
        keyClick(Qt.Key_Return)
        compare(app.section, "bar")
        verify(!reader.read(items[0]).selected && reader.read(items[4]).selected)
        mouseClick(items[2])
        compare(app.section, "look")
        verify(reader.activate(items[1]))
        compare(app.section, "style")
        app.go("nothing", "")
        compare(app.section, "style")
    }

    // As from another version of Orla. The window was empty (found in the virtual machine, spec 0037).
    function test_unknownSection() {
        const fresh = createTemporaryObject(windowType, suite)
        fresh.requested(["nothing", "at all"])
        compare(fresh.section, "home")
        tryVerify(() => descendants(fresh.contentItem, item => item instanceof SectionPage && item.visible).length === 1)
        fresh.requested(["look"])
        fresh.requested(["nothing"])
        compare(fresh.section, "look")
        fresh.close()
        takeKeyboard()
    }

    // Reads what each preference is after each change: a control that shows one thing and stores another would fail.
    function test_everyControlChangesItsPreference_data() {
        // The services of the network and of Bluetooth change more than their own row: they have tests of their own.
        // The storage, the discs and the copy of the preferences have nothing that is kept.
        return choices_data().filter(one => !["home", "style", "keys", "priv", "about", "net", "bt", "store", "backup"].includes(one.section))
    }
    function test_everyControlChangesItsPreference(data) {
        open(data.section, "", data.thing)
        const count = controlsOf(page()).length
        let checked = 0
        for (let i = 0; i < count; ++i) {
            const control = controlsOf(page())[i]
            const before = control.value, title = control.title, spec = control.spec
            if (!control.enabled || !["switch", "range", "choice", "list"].includes(control.kind)) {
                continue
            }
            ++checked
            const part = focusOn(control)
            switch (control.kind) {
            case "switch":
                keyClick(Qt.Key_Space)
                tryCompare(control, "value", !before, 1000, title)
                compare(reader.read(part).checked, !before)
                keyClick(Qt.Key_Space)
                break
            case "range":
                keyClick(Qt.Key_End)
                tryCompare(control, "value", spec.to, 1000, title)
                keyClick(Qt.Key_Home)
                tryCompare(control, "value", spec.from, 1000, title)
                keyClick(Qt.Key_Right)
                tryCompare(control, "value", spec.from + spec.step, 1000, title)
                control.set(before)
                break
            case "choice":
                // One after the other, because the one of the energy waits for a service.
                for (let j = spec.options.findIndex(option => option[0] === before); j >= 0; --j) {
                    keyClick(Qt.Key_Left)
                    tryCompare(control, "value", spec.options[Math.max(0, j - 1)][0], 1000, title)
                }
                for (const [name, text] of spec.options) {
                    tryCompare(control, "value", name, 1000, title)
                    compare(reader.read(focused()).name, text)
                    keyClick(Qt.Key_Right)
                }
                control.set(before)
                break
            case "list": {
                const place = spec.options.findIndex(option => option[0] === before)
                for (let j = 0; j < spec.options.length; ++j) {
                    focusOn(controlsOf(page())[i])
                    keyClick(Qt.Key_Return)
                    keyClick(Qt.Key_Home)
                    for (let k = 0; k < j; ++k) {
                        keyClick(Qt.Key_Down)
                    }
                    compare(reader.read(focused()).name, spec.options[j][1])
                    keyClick(Qt.Key_Return)
                    tryVerify(() => controlsOf(page())[i].value === spec.options[j][0], 1000, `${title} ${spec.options[j][1]}`)
                }
                controlsOf(page())[i].set(before)
                verify(place >= 0)
                break
            }
            }
            tryVerify(() => controlsOf(page())[i].value === before, 1000, `${title} goes back`)
        }
        verify(checked > 0)
    }
    // The pointer does the same, and a list closes when something else is clicked.
    function test_controlsWithThePointer() {
        open("access")
        const contrast = controlsOf(row("Alto contraste"))[0]
        mouseClick(contrast)
        verify(Appearance.highContrast)
        mouseClick(contrast)
        verify(!Appearance.highContrast)
        const size = controlsOf(row("Tamanho do texto"))[0]
        const slider = focusable(size)
        mousePress(slider, slider.width * .2, slider.height / 2)
        mouseMove(slider, slider.width - 2, slider.height / 2)
        mouseRelease(slider, slider.width - 2, slider.height / 2)
        compare(Appearance.textScale, 135)
        Appearance.textScale = 100
        open("look")
        const letters = controlsOf(row("Letra"))[0]
        mouseClick(letters)
        const menu = () => descendants(app.contentItem, item => item instanceof MenuItemButton)
        tryVerify(() => menu().length === 4)
        compare(menu().map(item => reader.read(item).checked), [true, false, false, false])
        mouseClick(app.contentItem, 20, 600)
        tryVerify(() => menu().length === 0)
        compare(app.section, "look")
        compare(Appearance.font, "onest")
    }

    // The rows of the programs that play move when one of them stops.
    function test_rowsThatMove() {
        open("access")
        const heard = []
        const about = name => ({
            kind: "range", from: 0, to: 100, step: 1, unit: "%", value: 50, set: value => heard.push([name, value]), done: () => heard.push([name, "done"])
        })
        const control = createTemporaryObject(controlType, app.contentItem, { spec: about("first"), title: "x", room: 300, menu: null, z: 9 })
        waitForPolish(app)
        const slider = focusable(control)
        mousePress(slider, slider.width / 2, slider.height / 2)
        control.spec = about("second")
        mouseMove(slider, slider.width * .75, slider.height / 2)
        mouseRelease(slider, slider.width * .75, slider.height / 2)
        verify(heard.length > 1 && heard.every(([name]) => name === "first"), JSON.stringify(heard))
        wait(0)
        heard.length = 0
        slider.forceActiveFocus(Qt.TabFocusReason)
        keyClick(Qt.Key_Right)
        verify(heard.length > 0 && heard.every(([name]) => name === "second"), JSON.stringify(heard))
        // As for the one that opens something.
        const press = name => ({ kind: "action", text: "Go", run: () => heard.push(name) })
        const other = createTemporaryObject(controlType, app.contentItem, { spec: press("first"), title: "y", room: 300, menu: null, y: 60, z: 9 })
        waitForPolish(app)
        heard.length = 0
        const pressed = focusable(other)
        mousePress(pressed)
        other.spec = press("second")
        waitForPolish(app)
        mouseRelease(focusable(other))
        verify(!heard.includes("second"), JSON.stringify(heard))
    }

    // From the option in use, as in any list.
    function test_listByKeyboard() {
        const menu = () => descendants(app.contentItem, item => item instanceof MenuItemButton)
        open("home")
        for (const [key, font] of [[Qt.Key_Down, "system"], [Qt.Key_Down, "serif"], [Qt.Key_Up, "system"], [Qt.Key_Home, "onest"]]) {
            keyClick(Qt.Key_F, Qt.ControlModifier)
            type("letra")
            keyClick(Qt.Key_Return)
            tryVerify(() => focused() instanceof SelectButton)
            keyClick(Qt.Key_Return)
            verify(focused() instanceof MenuItemButton, `the focus is in ${focused()}`)
            verify(focused().checked)
            keyClick(key)
            keyClick(Qt.Key_Return)
            compare(Appearance.font, font)
            tryVerify(() => menu().length === 0)
            verify(focused() instanceof SelectButton)
        }
    }

    function test_search_data() {
        return [
            { tag: "without accents", text: "transparencia", first: "Transparência", section: "look" },
            { tag: "capital letters", text: "CURSOR GRANDE", first: "Cursor grande", section: "access" },
            { tag: "name of a section", text: "atalhos", first: "Atalhos", section: "keys" },
            { tag: "words of a note", text: "sem transparencia", first: "Alto contraste", section: "access" },
            { tag: "an option", text: "discos", first: "Desenho dos botões", section: "windows" }
        ]
    }
    function test_search(data) {
        open("home")
        keyClick(Qt.Key_F, Qt.ControlModifier)
        type(data.text)
        const shown = page()
        verify(shown instanceof SearchPage)
        compare(shown.search, data.text)
        compare(shown.results[0]?.title, data.first)
        compare(shown.results[0].section, data.section)
        // Enter goes to the first one, which has the focus and is in sight.
        keyClick(Qt.Key_Return)
        compare(app.section, data.section)
        waitForPolish(app)
        if (data.tag !== "name of a section") {
            const line = row(data.first)
            tryVerify(() => descendants(line, item => item === focused()).length === 1, 1000, `the focus went to ${focused()}`)
            const place = line.mapToItem(page(), 0, 0)
            verify(place.y >= 0 && place.y + line.height <= page().height)
        }
    }
    // One of the things that may be found is the time, that is another one each second.
    function test_searchKeepsTheFocus() {
        open("home")
        keyClick(Qt.Key_F, Qt.ControlModifier)
        type("a")
        verify(page().results.length > 5)
        const isResult = () => descendants(page(), item => item === focused()).length === 1
        for (let i = 0; i < 30 && !isResult(); ++i) {
            keyClick(Qt.Key_Tab)
        }
        const one = focused()
        verify(isResult(), `${one}`)
        wait(1200)
        compare(focused(), one)
        keyClick(Qt.Key_Escape)
    }
    function test_searchWithoutResults() {
        open("bar")
        keyClick(Qt.Key_F, Qt.ControlModifier)
        type("zzz")
        compare(page().results.length, 0)
        compare(descendants(page(), item => reader.read(item).role === "AlertMessage").length, 1)
        keyClick(Qt.Key_Return)
        verify(page() instanceof SearchPage)
        // Escape gives the page of before back.
        keyClick(Qt.Key_Escape)
        verify(page() instanceof SectionPage)
        compare(app.section, "bar")
    }
    // The search and the pages read the same descriptions, so every row can be found by its own name.
    function test_everyRowIsFound() {
        const catalog = descendants(app.contentItem, item => item instanceof SideBar)[0].sections
        for (const section of catalog.all) {
            for (const group of section.groups) {
                for (const line of group.rows) {
                    const found = catalog.search(line.title)
                    verify(found.length === 24 || found.some(one => one.section === section.name && one.row === line.title),
                        `${section.name}: ${line.title}`)
                }
            }
        }
        compare(catalog.search("  ").length, 0)
        verify(catalog.search("a").length <= 24)
    }

    function test_textFits_data() {
        const rows = []
        for (const scale of [85, 100, 135]) {
            for (const width of [410, 640, 820, 990, 1400]) {
                for (const one of choices_data()) {
                    rows.push(Object.assign({}, one, { tag: `${one.tag} ${width} ${scale}`, width: width, scale: scale }))
                }
            }
        }
        return rows
    }
    function test_textFits(data) {
        app.width = data.width
        Appearance.textScale = data.scale
        const shown = open(data.section, "", data.thing)
        for (const label of descendants(shown, item => item instanceof Text && item.text !== "")) {
            verify(!label.truncated, `"${label.text}" is cut`)
            verify(label.width >= Math.floor(label.contentWidth), `"${label.text}" is wider than its place`)
            const place = label.mapToItem(shown, Qt.rect(0, 0, label.width, label.height))
            verify(place.x >= 0 && place.right <= shown.width + .5, `"${label.text}" is outside: ${place}`)
        }
        for (const line of rowsOf(shown)) {
            const words = descendants(line, item => item instanceof Text && (item.text === line.title || item.text === line.note))
            for (const control of controlsOf(line)) {
                const place = control.mapToItem(shown, Qt.rect(0, 0, control.width, control.height))
                verify(place.x >= 0 && place.right <= shown.width, `the control of "${line.title}" is outside: ${place}`)
                for (const label of words) {
                    const text = label.mapToItem(shown, Qt.rect(0, 0, label.contentWidth, label.contentHeight))
                    const apart = text.right <= place.x + .5 || place.right <= text.x + .5 || text.bottom <= place.y + 1 || place.bottom <= text.y + 1
                    verify(apart, `the control of "${line.title}" is over its text: ${place} and ${text}`)
                }
            }
        }
    }

    // None of the five is the one in use, and each one can still be chosen.
    function test_ownWallpaper() {
        Desktop.wallpaper = "own-0123456789abcdef"
        open("wall")
        const cards = descendants(page(), item => item instanceof ChoiceCard)
        compare(cards.filter(card => card.checked).length, 0)
        mouseClick(cards[1])
        compare(Desktop.wallpaper, "dunas")
        verify(cards[1].checked)
        Desktop.wallpaper = "orla"
    }

    function test_cardsByKeyboard_data() {
        return [
            { tag: "style", wanted: ["horizonte", "cais", "farol", "ilhas"], keys: [Qt.Key_Right, Qt.Key_Down, Qt.Key_Left, Qt.Key_Up], value: () => Desktop.style },
            { tag: "look", wanted: ["dark", "time", "dark", "light"], keys: [Qt.Key_Right, Qt.Key_Right, Qt.Key_Left, Qt.Key_Left], value: () => Appearance.theme },
            { tag: "wall", wanted: ["dunas", "serra", "dunas", "orla"], keys: [Qt.Key_Right, Qt.Key_Right, Qt.Key_Left, Qt.Key_Left], value: () => Desktop.wallpaper }
        ]
    }
    function test_cardsByKeyboard(data) {
        open(data.tag)
        const cards = descendants(page(), item => item instanceof ChoiceCard)
        cards[0].forceActiveFocus(Qt.TabFocusReason)
        keyClick(Qt.Key_Return)
        for (let i = 0; i < data.keys.length; ++i) {
            keyClick(data.keys[i])
            verify(focused().visualFocus, "the focus is seen")
            keyClick(i % 2 ? Qt.Key_Space : Qt.Key_Return)
            compare(data.value(), data.wanted[i])
            verify(reader.read(focused()).checked && reader.read(focused()).checkable)
        }
        // At the end of the line it stays.
        keyClick(Qt.Key_Left)
        compare(focused(), cards[0])
    }

    function dialog() {
        return descendants(app.contentItem, item => reader.read(item).role === "Dialog")[0]
    }
    function buttons(place, name) {
        return descendants(place, item => item.visible && item.text === name && reader.read(item).role === "Button")
    }
    function test_ownStyles() {
        open("style")
        Desktop.style = "ilhas"
        Desktop.arrangement.dockSize = 54
        compare(Desktop.style, "")
        const save = buttons(page(), "Salvar como estilo")[0]
        page().reveal(save)
        mouseClick(save)
        tryVerify(() => dialog() !== undefined)
        compare(reader.read(dialog()).name, "Salvar este arranjo")
        verify(dialog().height > 100)
        const field = focused()
        compare(field.text, "Meu estilo")
        // One of the names of Orla is not taken twice, and an empty one is none.
        type("Leme")
        keyClick(Qt.Key_Return)
        verify(dialog() !== undefined)
        compare(Desktop.ownStyles.length, 0)
        verify(descendants(dialog(), item => item instanceof TextField)[0].error !== "")
        keyClick(Qt.Key_A, Qt.ControlModifier)
        keyClick(Qt.Key_Backspace)
        keyClick(Qt.Key_Return)
        verify(dialog() !== undefined)
        type("Mesa de trabalho")
        keyClick(Qt.Key_Return)
        tryVerify(() => dialog() === undefined)
        compare(Desktop.ownStyles.length, 1)
        compare(Desktop.ownStyle, "Mesa de trabalho")
        // Another one, and back with a click.
        Desktop.arrangement.dockSize = 60
        compare(Desktop.ownStyle, "")
        const card = descendants(page(), item => item.text === "Mesa de trabalho" && item.activeFocusOnTab)[0]
        verify(card)
        // In a row of its own, once its picture has its place.
        tryVerify(() => card.height > card.width / 2 && card.mapToItem(page().contentItem, 0, 0).y > card.height)
        waitForPolish(app)
        page().reveal(card)
        mouseClick(card, card.width / 2, 20)
        compare(Desktop.ownStyle, "Mesa de trabalho")
        compare(Desktop.arrangement.dockSize, 54)
        // Its removal asks before.
        const remove = buttons(page(), "Excluir o estilo Mesa de trabalho")[0]
        verify(remove)
        mouseClick(remove)
        tryVerify(() => dialog() !== undefined)
        keyClick(Qt.Key_Escape)
        tryVerify(() => dialog() === undefined)
        compare(Desktop.ownStyles.length, 1)
        mouseClick(remove)
        tryVerify(() => dialog() !== undefined)
        mouseClick(buttons(dialog().parent, "Excluir")[0])
        tryVerify(() => dialog() === undefined)
        compare(Desktop.ownStyles.length, 0)
        compare(Desktop.arrangement.dockSize, 54)
        Desktop.style = "ilhas"
    }

    function test_accentColor() {
        open("look")
        const swatches = descendants(page(), item => item instanceof Swatch)
        compare(swatches.length, 7)
        compare(swatches.map(item => reader.read(item).role), swatches.map(() => "RadioButton"))
        swatches[0].forceActiveFocus(Qt.TabFocusReason)
        for (const name of ["coral", "sol", "mata", "ceu", "ameixa"]) {
            keyClick(Qt.Key_Right)
            keyClick(Qt.Key_Space)
            compare(Appearance.accent, name)
            verify(reader.read(focused()).checked && reader.read(focused()).checkable)
        }
        keyClick(Qt.Key_Right)
        keyClick(Qt.Key_Space)
        tryVerify(() => dialog() !== undefined)
        const field = descendants(dialog().parent, item => item instanceof TextField)[0]
        field.forceActiveFocus()
        field.selectAll()
        type("#12345")
        verify(field.error !== "")
        keyClick(Qt.Key_Return)
        verify(dialog() !== undefined)
        compare(Appearance.accent, "ameixa")
        type("6")
        compare(field.error, "")
        keyClick(Qt.Key_Return)
        tryVerify(() => dialog() === undefined)
        compare(Appearance.accent, "custom")
        verify(Qt.colorEqual(Appearance.customAccent, "#123456"))
        Appearance.accent = "mare"
    }

    function asked(order) {
        tryVerify(() => samples.asked.length > 0, 2000, order)
        compare(samples.asked, [order])
        samples.forget()
    }
    function test_desktops() {
        samples.forget()
        open("desks")
        const names = () => controlsOf(page()).filter(control => control.kind === "text")
        compare(names().map(control => control.value), ["Desktop 1", "Desktop 2"])
        compare(row("Área atual").note, "Vazia")
        compare(row("Área 2").note, "1 janela")
        const field = focusOn(names()[1])
        keyClick(Qt.Key_A, Qt.ControlModifier)
        type("Estudo")
        keyClick(Qt.Key_Return)
        asked("rename 2 Estudo")
        // Until the shell tells the new name, the old one is there. Escape gives it back too.
        compare(field.text, "Desktop 2")
        type("x")
        keyClick(Qt.Key_Escape)
        compare(field.text, "Desktop 2")
        const actions = line => controlsOf(row(line)).filter(control => control.kind === "action")
        compare(actions("Área atual").map(control => control.enabled), [false, true, true])
        compare(actions("Área 2").map(control => control.enabled), [true, false, true])
        mouseClick(actions("Área 2")[0])
        asked("move 2 -1")
        mouseClick(actions("Área 2")[2])
        asked("remove 2")
        mouseClick(controlsOf(row("Nova área"))[0])
        asked("add")
        samples.startShell(1)
        tryVerify(() => names().length === 1)
        verify(!actions("Área atual")[2].enabled)
        // A wallpaper for each one.
        samples.startShell(3)
        tryVerify(() => names().length === 3)
        Desktop.wallpaperPerDesktop = true
        const lists = () => controlsOf(page()).filter(control => control.kind === "list")
        tryVerify(() => lists().length === 3)
        lists()[2].set("serra")
        compare(Desktop.desktopWallpapers["3"], "serra")
        compare(lists().map(control => control.value), ["orla", "orla", "serra"])
        // With a picture of the person, which is not one of the five, it is there too.
        compare(lists()[1].spec.options.length, 5)
        Desktop.setDesktopWallpaper("2", "own-0123456789abcdef")
        compare(lists()[1].spec.options[5], ["own-0123456789abcdef", "Imagem sua"])
        compare(lists()[1].value, "own-0123456789abcdef")
        Desktop.setDesktopWallpaper("2", "")
        Desktop.setDesktopWallpaper("3", "")
        Desktop.wallpaperPerDesktop = false
    }

    // Nothing is offered as if it worked.
    function test_withoutAShell() {
        open("desks")
        const add = () => row("Nova área")
        compare(add().note, "Ou arraste uma janela até “Nova área” na visão geral")
        samples.stopShell()
        tryCompare(add(), "note", "A área de trabalho do Orla não está respondendo")
        verify(!focusable(controlsOf(add())[0]) || !focusable(controlsOf(add())[0]).enabled)
        verify(controlsOf(page()).filter(control => control.kind === "text").every(control => !focusable(control)?.enabled))
        open("windows")
        compare(row("Janelas desta área").note, "A área de trabalho do Orla não está respondendo")
        open("home")
        compare(descendants(page(), item => item instanceof Tile).map(tile => tile.note), ["Bateria", "Rede", "Armazenamento"])
        samples.startShell(2, false)
        open("windows")
        tryCompare(row("Janelas desta área"), "note", "O gerenciador de janelas não está respondendo")
        // There is no registry of shortcuts in this bus.
        open("keys")
        compare(row("Fechar janela").note, "O gerenciador de janelas não está respondendo")
        verify(!controlsOf(row("Fechar janela"))[0].enabled || !focusable(controlsOf(row("Fechar janela"))[0]).enabled)
    }

    // The button of a row, once it is in sight.
    function button(line, text = "") {
        const control = controlsOf(line).find(one => one.kind === "button" && (text === "" || one.value === text))
        verify(control, `${line.title} has no button ${text}`)
        return focusOn(control)
    }
    function flip(title) {
        focusOn(toggleOf(title))
        keyClick(Qt.Key_Space)
    }
    function titles() {
        return rowsOf(page()).map(line => line.title)
    }
    function toggleOf(title) {
        const controls = controlsOf(row(title))
        return controls.find(control => control.kind === "switch") ?? controls[0]
    }
    // As the other tests find it.
    function isBack() {
        return Network.current.name === "Orla-Casa" && Network.current.step === ""
    }
    function goBack() {
        Network.join(things[0].thing)
        tryVerify(() => isBack())
    }

    function test_networks() {
        open("net")
        tryVerify(() => !Network.scanning)
        compare(titles(), ["Wi-Fi", "Rede com fio", "Modo avião", "Orla-Casa", "Farol 5G", "Café do Porto", "Orla-Casa 2.4", "Convidados",
            "Vizinho do 302", "Procurar de novo", "Rede oculta", "Ponto de acesso"])
        compare(["Wi-Fi", "Rede com fio", "Orla-Casa", "Farol 5G", "Café do Porto", "Vizinho do 302"].map(name => row(name).note),
            ["Conectado a Orla-Casa", "Sem cabo", "Conectada, 5 GHz", "Protegida, sinal forte", "Aberta, sinal bom", "Protegida, sinal fraco"])
        compare(descendants(row("Orla-Casa"), item => item instanceof Button).length, 0)

        mouseClick(button(row("Café do Porto")))
        tryVerify(() => row("Café do Porto").note === "Conectada, 2,4 GHz")
        compare(titles().slice(3, 5), ["Café do Porto", "Orla-Casa"])
        compare(row("Orla-Casa").note, "Salva, sinal forte")

        // Its own page, by keyboard, where the way back has the focus.
        const details = descendants(row("Café do Porto"), item => item instanceof IconButton)[0]
        compare(reader.read(details).name, "Detalhes de Café do Porto")
        details.forceActiveFocus(Qt.TabFocusReason)
        keyClick(Qt.Key_Space)
        tryVerify(() => reader.read(focused()).name === "Wi-Fi e rede")
        compare(titles(), ["Conectada", "Entrar automaticamente", "Rede limitada", "Endereço privado", "Servidor de nomes (DNS)", "Segurança", "Canal",
            "Velocidade do enlace", "Endereço IP", "Roteador", "Endereço físico", "Esquecer esta rede"])
        compare(["Segurança", "Canal", "Velocidade do enlace", "Endereço IP", "Roteador"].map(name => controlsOf(row(name))[0].value),
            ["Aberta, sem senha", "11, 2,4 GHz", "72 Mb/s", "192.168.4.27", "192.168.4.1"])
        const id = Network.current.id
        compare(row("Endereço privado").note, "Usa um endereço físico diferente em cada rede")
        for (const [title, name] of [["Entrar automaticamente", "automatic"], ["Rede limitada", "limited"], ["Endereço privado", "privateAddress"]]) {
            const before = Network.network(id)[name]
            flip(title)
            tryVerify(() => Network.network(id)[name] === !before, 5000, title)
            tryVerify(() => toggleOf(title).value === !before, 5000, title)
        }
        compare(row("Endereço privado").note, "Muda quando você se conectar de novo")
        toggleOf("Servidor de nomes (DNS)").set("family")
        tryVerify(() => Network.network(id).nameServer === "family")
        compare(toggleOf("Servidor de nomes (DNS)").value, "family")
        mouseClick(button(row("Conectada")))
        tryVerify(() => titles()[0] === "Salva")
        compare(titles().slice(5), ["Segurança", "Canal", "Esquecer esta rede"])
        mouseClick(button(row("Salva"), "Conectar"))
        tryVerify(() => titles()[0] === "Conectada")
        // Forgetting it leads back to all of them.
        mouseClick(button(row("Esquecer esta rede")))
        tryVerify(() => titles()[0] === "Wi-Fi")
        tryVerify(() => row("Café do Porto").note === "Aberta, sinal bom")
        mouseClick(button(row("Orla-Casa")))
        tryVerify(() => row("Orla-Casa").note === "Conectada, 5 GHz")
        // One that does not exist is not a page.
        open("net", "", "00")
        compare(titles()[0], "Wi-Fi")
    }
    function test_hiddenNetwork() {
        services.tell(["network", "hide", "Submarino", "open"])
        open("net")
        button(row("Rede oculta"))
        keyClick(Qt.Key_Space)
        tryVerify(() => reader.read(focused()).name === "Nome da rede")
        keyClick(Qt.Key_Return)
        compare(reader.read(focused()).description, "Digite alguma coisa")
        type("Submarino")
        keyClick(Qt.Key_Return)
        tryVerify(() => Network.current.name === "Submarino" && Network.current.step === "", 10000)
        Network.forget(Network.current.id)
        tryVerify(() => Network.current.id === "")
        goBack()
        waitForPolish(app)
        mouseClick(button(row("Rede oculta")))
        tryVerify(() => reader.read(focused()).name === "Nome da rede")
        type("Outra")
        keyClick(Qt.Key_Escape)
        verify(isBack())
        services.tell(["network", "gone", "Submarino"])
    }
    function test_cableAndAccessPoint() {
        open("net")
        compare(row("Ponto de acesso").note, "Precisa de outra conexão para dividir, como um cabo")
        verify(!focusable(toggleOf("Ponto de acesso"))?.enabled)
        services.tell(["network", "plug"])
        tryVerify(() => row("Rede com fio").note === "Conectada, 1000 Mb/s")
        compare(toggleOf("Rede com fio").value, "192.168.4.27")
        tryVerify(() => row("Ponto de acesso").note === "Divide a conexão deste computador com outros aparelhos")
        flip("Ponto de acesso")
        tryVerify(() => titles().includes("Senha do ponto de acesso"))
        compare(row("Ponto de acesso").note, `Rede “${Hotspot.name}” visível por perto`)
        // Only after it was asked for, and not any more after the end.
        const secret = () => toggleOf("Senha do ponto de acesso")
        compare(secret().value, "Mostrar")
        mouseClick(button(row("Senha do ponto de acesso")))
        tryVerify(() => /^[a-z0-9]{12}$/i.test(secret().value), 5000, secret().value)
        flip("Ponto de acesso")
        tryVerify(() => !titles().includes("Senha do ponto de acesso"))
        flip("Ponto de acesso")
        tryVerify(() => titles().includes("Senha do ponto de acesso"))
        compare(secret().value, "Mostrar")
        flip("Ponto de acesso")
        tryVerify(() => !Hotspot.on)
        services.tell(["network", "unplug"])
        tryVerify(() => row("Rede com fio").note === "Sem cabo")
        goBack()
    }
    function test_airplaneMode() {
        open("net")
        flip("Modo avião")
        tryVerify(() => !Network.enabled && !Bluetooth.enabled)
        tryVerify(() => titles().length === 3)
        compare(titles(), ["Wi-Fi", "Rede com fio", "Modo avião"])
        compare(row("Wi-Fi").note, "Desligado pelo modo avião")
        compare(reader.read(focused()).name, "Modo avião")
        open("bt")
        compare(titles(), ["Bluetooth"])
        compare(row("Bluetooth").note, "Desligado pelo modo avião")
        open("net")
        flip("Modo avião")
        tryVerify(() => Network.enabled && Bluetooth.enabled)
        tryVerify(() => titles().includes("Farol 5G"))
        goBack()
    }
    function test_devices() {
        open("bt")
        compare(titles(), ["Bluetooth", "Ficar visível", "Fone Concha", "Procurar aparelhos"])
        compare(rowsOf(page()).map(line => line.note), ["Nenhum aparelho conectado", "Outros aparelhos encontram “orla-dev”", "Desconectado",
            "Deixe o aparelho em modo de pareamento"])
        flip("Ficar visível")
        tryVerify(() => Bluetooth.visible)
        keyClick(Qt.Key_Space)
        tryVerify(() => !Bluetooth.visible)
        mouseClick(button(row("Fone Concha")))
        tryVerify(() => row("Fone Concha").note === "Conectado, 82% de bateria")
        compare(row("Bluetooth").note, "1 aparelho conectado")

        mouseClick(button(row("Procurar aparelhos")))
        tryVerify(() => titles().includes("Procurando aparelhos por perto"))
        tryVerify(() => titles().includes("Teclado Vela") && titles().includes("Mouse Seixo"))
        mouseClick(button(row("Procurando aparelhos por perto"), "Parar"))
        tryVerify(() => titles().includes("Procurar aparelhos"))
        mouseClick(button(row("Mouse Seixo"), "Parear"))
        tryVerify(() => row("Mouse Seixo").note === "Conectado, 91% de bateria")

        // The page of one of them, while its sound comes and goes.
        open("bt", "", things[1].thing)
        compare(titles(), ["Conectado", "Nome", "Carga", "Esquecer este aparelho"])
        compare([row("Carga").note, toggleOf("Carga").value], ["Cheia", "82%"])
        services.tell(["bluetooth", "battery", "fone", "12"])
        tryVerify(() => row("Carga").note === "Carregue em breve")
        const before = Sound.output.id
        const sound = "bluez_output.00_00_00_00_00_01.1"
        services.obey(`add-output ${sound} Fone`)
        tryVerify(() => titles().includes("Usar para o som"))
        toggleOf("Usar para o som").set(true)
        tryVerify(() => Sound.output.id === sound)
        tryVerify(() => toggleOf("Usar para o som").value)
        toggleOf("Usar para o som").set(false)
        tryVerify(() => Sound.output.id !== sound)
        services.obey(`remove-output ${sound}`)
        tryVerify(() => !titles().includes("Usar para o som"))
        Sound.useOutput(before)

        mouseClick(button(row("Nome"), "Renomear"))
        tryVerify(() => reader.read(focused()).name === "Nome")
        compare(reader.read(focused()).content, "Fone Concha")
        type("Fone de casa")
        keyClick(Qt.Key_Return)
        tryVerify(() => row("Nome").note === "Fone de casa")
        compare(descendants(page(), item => item instanceof PageTitle)[0].title, "Fone de casa")
        mouseClick(button(row("Conectado"), "Desconectar"))
        tryVerify(() => titles()[0] === "Desconectado")
        mouseClick(button(row("Esquecer este aparelho")))
        tryVerify(() => titles()[0] === "Bluetooth")
        tryVerify(() => !titles().includes("Fone de casa"))
        for (const order of ["stop", "start", "put fone"]) {
            services.tell(["bluetooth", ...order.split(" ")])
        }
        tryVerify(() => titles().length === 4 && titles().includes("Fone Concha"))
    }
    // The pages of what is not there say why, and the rest goes on.
    function test_withoutTheSystem() {
        open("net", "", things[0].thing)
        services.tell(["network", "stop"])
        tryVerify(() => titles()[0] === "Wi-Fi")
        compare(row("Wi-Fi").note, "O serviço de rede não está respondendo")
        services.tell(["bluetooth", "stop"])
        open("bt")
        tryVerify(() => row("Bluetooth").note === "Este computador não tem Bluetooth, ou o serviço não está respondendo")
        open("net")
        tryVerify(() => titles().length === 1)
        for (const order of ["network start", "network save Orla-Casa WPA3", "network join Orla-Casa", "bluetooth start", "bluetooth put fone"]) {
            services.tell(order.split(" "))
        }
        tryVerify(() => titles().includes("Farol 5G"))
        tryVerify(() => isBack())
        open("bt")
        tryVerify(() => titles().includes("Fone Concha"))
    }

    function test_programs() {
        open("apps")
        const titles = rowsOf(page()).map(line => line.title)
        compare(titles.slice(0, 5), ["Navegador", "Terminal", "Firefox", "Alacritty", "Another terminal"])
        const first = controlsOf(row("Firefox"))
        focusOn(first[0])
        keyClick(Qt.Key_Space)
        compare(Programs.atStart, ["firefox.desktop"])
        verify(first[0].value)
        keyClick(Qt.Key_Space)
        compare(Programs.atStart, [])
        compare(reader.read(focusable(first[1])).name, "Abrir Firefox")
    }

    // Spec 0018: who can send notices.
    function test_notices() {
        open("notif")
        compare(titles(), ["Não perturbe", "Ver como fica", "Backup", "Firefox", "gone"])
        compare(row("Backup").note, "Mostra avisos")
        verify(toggleOf("Backup").value)
        flip("Backup")
        tryCompare(row("Backup"), "note", "Em silêncio")
        compare(NoticePreferences.muted, ["name:Backup"])
        verify(!NoticePreferences.isMuted("firefox.desktop"))
        flip("Backup")
        tryCompare(NoticePreferences, "muted", [])
        // The same preference on the first page.
        flip("Não perturbe")
        open("home")
        verify(toggleOf("Não perturbe").value)
        flip("Não perturbe")
        verify(!NoticePreferences.quiet)
        // Nobody receives them in this bus, and the person is told.
        open("notif")
        button(row("Ver como fica"))
        keyClick(Qt.Key_Space)
        tryVerify(() => descendants(app.contentItem, item => item instanceof Label)
            .some(label => label.text === "Ninguém recebe os avisos nesta sessão"))
    }

    // Spec 0020.
    function test_storage() {
        open("store")
        tryVerify(() => !Storage.measuring && Storage.count > 0)
        const head = descendants(page(), item => item instanceof StorageHead)[0]
        compare(head.parts.map(part => `${part.name} ${Storage.text(part.bytes)}`), ["Imagens 1,5 MB", "Textos 420 KB", "Músicas 700 KB", "Outros 200 KB"])
        const texts = descendants(head, item => item instanceof Label).map(label => reader.read(label).name)
        compare(texts[0], "2,8 MB em arquivos")
        // Four folders and five files. The hidden ones are not there.
        compare(controlsOf(row("Itens"))[0].value, "8")
        compare(row("Onde tudo fica guardado").note, Storage.folder)
        verify(row("Este computador").note.includes(" livres de "))
        const bars = descendants(head, item => item instanceof Rectangle && item.height === Theme.storageBarHeight)
        compare(bars.length, 4)
        verify(bars[0].width > bars[2].width && bars[2].width > bars[1].width && bars[1].width > bars[3].width)
        fuzzyCompare(bars[3].x + bars[3].width, head.width - 2 * Theme.storagePadding, .1)
        // The first page has what is still free.
        open("home")
        const tile = descendants(page(), item => item instanceof Tile && item.note === "Armazenamento")[0]
        verify(tile.text.endsWith(" livres"), tile.text)
        mouseClick(tile)
        tryCompare(app, "section", "store")
    }
    function test_discs() {
        open("store")
        const message = () => descendants(app.contentItem, item => item instanceof Label).map(label => label.text)
        services.tell(["discs", "put", "sda", "stick", "32000000000", "ORLA"])
        services.tell(["discs", "put", "sdb", "card", "8000000000", "encrypted:COFRE"])
        tryVerify(() => titles().includes("ORLA") && titles().includes("Cartão de 8 GB"))
        compare(controlsOf(row("ORLA")).map(control => reader.read(focusable(control))).map(read => [read.name, read.description]),
            [["Abrir", "ORLA"], ["Ejetar", "ORLA"]])
        button(row("ORLA"))
        keyClick(Qt.Key_Space)
        tryVerify(() => row("ORLA").note.includes(" livres de "))
        // There is no application for folders among the samples, and the person is told.
        tryVerify(() => message().includes("Nenhum aplicativo para ver os arquivos está instalado"))

        // With a password, the wrong one first.
        for (const [password, result] of [["errada", "Essa senha não funcionou. Confira e tente de novo"], ["mar-aberto", ""]]) {
            button(row("Cartão de 8 GB"))
            keyClick(Qt.Key_Space)
            tryCompare(focused(), "echoMode", TextInput.Password)
            compare(reader.read(focused()).description, "Senha do disco")
            type(password)
            keyClick(Qt.Key_Return)
            if (result !== "") {
                tryVerify(() => message().includes(result))
                compare(Discs.locked, "")
            }
        }
        tryVerify(() => titles().includes("COFRE"))
        services.tell(["discs", "busy", "sda1"])
        const eject = title => {
            const control = controlsOf(row(title)).pop()
            focusOn(control)
            keyClick(Qt.Key_Space)
        }
        eject("ORLA")
        tryVerify(() => message().includes("ORLA está em uso. Feche o que estiver usando e tente de novo"))
        services.tell(["discs", "free", "sda1"])
        eject("ORLA")
        tryVerify(() => message().includes("Você já pode remover ORLA"))
        tryVerify(() => !titles().includes("ORLA"))
        eject("COFRE")
        tryVerify(() => Discs.all.length === 0)
    }

    // Spec 0023, R8, with the store that the portals use.
    function test_permissions() {
        // Below those of the files and of the notices.
        const lines = () => rowsOf(page()).slice(5).map(line => [line.title, line.row.note, controlsOf(line).length])
        open("priv")
        compare(titles().slice(0, 4), ["Abrir com um clique", "Mostrar modificados há pouco", "Mostrar arquivos em", "Painel de informações"])
        tryVerify(() => lines()[0][0] === "Não foi possível ler as permissões")
        samples.startPermissions()
        tryVerify(() => lines()[0][0] === "Nenhum aplicativo tem uma permissão guardada")
        samples.permit("screenshot", "screenshot", "firefox", "yes")
        samples.permit("devices", "camera", "firefox", "no")
        samples.permit("devices", "camera", "org.gone.App", "yes")
        samples.permit("screenshot", "screenshot", "", "ask")
        tryVerify(() => lines().length === 5)
        waitForPolish(app)
        compare(lines().slice(0, 3), [["Firefox", "Captura sem perguntar", 1], ["Firefox", "Não pode usar", 1], ["org.gone.App", "Usa sem perguntar", 1]])
        const headings = descendants(page(), item => item instanceof SettingsGroup).map(group => group.label)
        compare(headings.slice(0, 4), ["Arquivos", "Limpar", "Capturas de tela", "Câmera"])
        focusOn(controlsOf(rowsOf(page())[6])[0])
        compare(reader.read(focused()).name, "Retirar")
        compare(reader.read(focused()).description, "Firefox")
        keyClick(Qt.Key_Return)
        tryVerify(() => lines().length === 4)
        verify(!lines().some(line => line[1] === "Não pode usar"))
        samples.stopPermissions()
    }

    // Spec 0027, R9 and R10.
    function test_files() {
        open("priv")
        for (const [title, property] of [["Abrir com um clique", "oneClick"], ["Mostrar modificados há pouco", "recents"], ["Painel de informações", "info"]]) {
            const before = FilePreferences[property]
            const item = focusOn(toggleOf(title))
            compare(item.checked, before)
            keyClick(Qt.Key_Space)
            compare(FilePreferences[property], !before)
            keyClick(Qt.Key_Space)
            compare(FilePreferences[property], before)
        }
        const [views] = controlsOf(row("Mostrar arquivos em"))
        views.set("list")
        compare(FilePreferences.view, "list")
        views.set("grid")
        // The same one in two sections.
        open("access")
        focusOn(toggleOf("Abrir com um clique"))
        keyClick(Qt.Key_Space)
        verify(FilePreferences.oneClick)
        open("priv")
        verify(focusable(toggleOf("Abrir com um clique")).checked)
        FilePreferences.oneClick = false
    }
    function test_trash() {
        open("store")
        tryCompare(row("Lixeira").row, "note", "Vazia")
        compare(controlsOf(row("Lixeira")).length, 0)
        samples.write(samples.file("Notas/a mais.txt"), "nada")
        Errands.trash([Places.entryOf(samples.file("Notas/a mais.txt"))])
        tryVerify(() => row("Lixeira").row.note === "1 item")
        waitForPolish(app)
        focusOn(controlsOf(row("Lixeira"))[0])
        keyClick(Qt.Key_Space)
        tryVerify(() => dialog() !== undefined)
        verify(messages().includes("Esvaziar a lixeira?"))
        // Nothing is erased by who just goes on with Enter.
        compare(focused().text, "Cancelar")
        keyClick(Qt.Key_Escape)
        tryVerify(() => dialog() === undefined)
        compare(row("Lixeira").row.note, "1 item")
        focusOn(controlsOf(row("Lixeira"))[0])
        keyClick(Qt.Key_Space)
        // And how much is free is asked again.
        const told = createTemporaryObject(spyType, app, { target: Storage, signalName: "changed" })
        confirm("Esvaziar")
        tryVerify(() => row("Lixeira").row.note === "Vazia")
        tryVerify(() => told.count > 0)
    }

    // Spec 0028, R8: what the shell keeps, and only while there is one.
    function test_storedNotices() {
        open("priv")
        const notes = () => row("Avisos guardados").row.note
        tryVerify(() => notes() === "Só dentro de uma sessão do Orla")
        compare(controlsOf(row("Avisos guardados")).length, 0)
        samples.keepNotices(1)
        tryVerify(() => notes() === "1 aviso")
        samples.keepNotices(3)
        tryVerify(() => notes() === "3 avisos")
        waitForPolish(app)
        focusOn(controlsOf(row("Avisos guardados"))[0])
        keyClick(Qt.Key_Space)
        tryVerify(() => notes() === "Nenhum")
        compare(controlsOf(row("Avisos guardados")).length, 0)
        samples.keepNotices(-1)
        tryVerify(() => notes() === "Só dentro de uma sessão do Orla")
    }

    // Spec 0027, R11: a copy of the preferences, one that comes back, and all as it was at first.
    function confirm(text) {
        tryVerify(() => dialog() !== undefined)
        waitForPolish(app)
        mouseClick(buttons(dialog(), text)[0])
        tryVerify(() => dialog() === undefined)
    }
    function chooserFor(title) {
        takeKeyboard()
        focusOn(controlsOf(row(title))[0])
        keyClick(Qt.Key_Space)
        tryVerify(() => samples.over(app) !== null)
        const window = samples.over(app)
        tryCompare(window.contentItem, "width", window.width)
        waitForPolish(window)
        return window
    }
    function test_backup() {
        open("backup")
        compare(titles(), ["Guardar uma cópia", "Trazer de volta", "Atualizações", "Restaurar só as preferências"])
        Desktop.style = "ilhas"
        Appearance.accent = "coral"
        focusOn(controlsOf(row("Guardar uma cópia"))[0])
        keyClick(Qt.Key_Space)
        tryVerify(() => messages().some(text => text.startsWith("Cópia guardada: Preferências do Orla.json, em ")))
        const copy = samples.file("Preferências do Orla.json")
        compare(JSON.parse(samples.contentOf(copy)).preferences.Appearance.Accent, "coral")
        // Another one stays beside of it.
        keyClick(Qt.Key_Space)
        tryVerify(() => messages().some(text => text.startsWith("Cópia guardada: Preferências do Orla 2.json, em ")))

        // One that is not of the preferences changes nothing.
        Appearance.accent = "mata"
        const other = samples.file("Outra coisa.json")
        samples.write(other, "{\"accent\": \"coral\"}")
        PreferenceCopy.look(other)
        tryVerify(() => messages().includes("Esse arquivo não tem preferências do Orla"))
        compare(Appearance.accent, "mata")

        // The window where the person chooses: over the settings, only with such files, and gone without an answer.
        let window = chooserFor("Trazer de volta")
        compare(window.title, "Escolha um arquivo de preferências")
        compare(window.modality, Qt.WindowModal)
        window.choice.cancel()
        tryVerify(() => samples.over(app) === null)
        verify(dialog() === undefined)
        window = chooserFor("Trazer de volta")
        window.choice.selection = [Places.entryOf(copy)]
        verify(window.choice.ready)
        window.choice.accept()
        tryVerify(() => samples.over(app) === null)
        tryVerify(() => dialog() !== undefined)
        verify(messages().includes("Trazer estas preferências de volta?"))
        compare(Appearance.accent, "mata")
        confirm("Trazer de volta")
        tryCompare(Appearance, "accent", "coral")
        tryVerify(() => messages().includes("Preferências recuperadas"))
        compare(Desktop.style, "ilhas")
        for (const one of ["Preferências do Orla.json", "Preferências do Orla 2.json", "Outra coisa.json"]) {
            samples.remove(samples.file(one))
        }
    }
    function test_restore() {
        open("backup")
        Appearance.accent = "coral"
        Appearance.textScale = 110
        compare(Appearance.textScale, 110)
        waitForPolish(app)
        const own = Desktop.ownStyles.length
        focusOn(controlsOf(row("Restaurar só as preferências"))[0])
        keyClick(Qt.Key_Space)
        tryVerify(() => dialog() !== undefined)
        verify(messages().includes("Restaurar as preferências?"))
        confirm("Restaurar")
        tryCompare(Appearance, "accent", "mare")
        tryCompare(Appearance, "textScale", 100)
        tryVerify(() => messages().includes("Preferências restauradas"))
        compare(Desktop.ownStyles.length, own)
        Appearance.motion = false
    }

    // Spec 0024. The accounts and the program that changes a password are invented.
    function messages() {
        return descendants(app.contentItem, item => item instanceof Label).map(label => label.text)
    }
    function accept(text) {
        tryVerify(() => dialog() !== undefined)
        type(text)
        keyClick(Qt.Key_Return)
    }
    function test_ownAccount() {
        open("user")
        const head = descendants(page(), item => item instanceof AccountHead)[0]
        const pictures = descendants(head, item => reader.read(item).role === "RadioButton")
        compare(pictures.map(item => reader.read(item).name).slice(0, 8),
            ["Letra do nome", "Onda", "Vela", "Farol", "Folha", "Concha", "Peixe", "Foto Orla"])
        verify(pictures[0].checked)
        pictures[2].forceActiveFocus(Qt.TabFocusReason)
        keyClick(Qt.Key_Space)
        compare(AccountPreferences.face, "fSail")
        verify(reader.read(pictures[2]).checked && !reader.read(pictures[0]).checked)
        const side = descendants(app.contentItem, item => item instanceof SideBar)[0]
        compare(descendants(side, item => item instanceof AccountFace)[0].symbol, "fSail")
        mouseClick(pictures[7])
        const face = descendants(side, item => item instanceof AccountFace)[0]
        tryVerify(() => face.pictured)
        controlsOf(row("Cor da conta"))[0].set("coral")
        verify(Qt.colorEqual(pictures[0].contentItem.color, Theme.accents.coral.light))
        controlsOf(row("Cor da conta"))[0].set("mare")

        const change = (title, text) => {
            focusOn(controlsOf(row(title))[0])
            keyClick(Qt.Key_A, Qt.ControlModifier)
            type(text)
            keyClick(Qt.Key_Return)
        }
        change("Seu nome", "Vera Maria")
        tryCompare(Accounts.own, "name", "Vera Maria")
        change("Nome deste computador", "Barco")
        tryCompare(ComputerName, "name", "Barco")
        verify(descendants(side, item => reader.read(item).name === "Contas: Vera Maria, no computador Barco").length > 0)
        // What the system does not accept is told, and the field shows again what there is.
        services.tell(["accounts", "refuse", "name"])
        ignoreWarning(/SetRealName.* was refused/)
        change("Seu nome", "Outra")
        tryVerify(() => messages().includes("Nada mudou: o sistema pede alguém que administre este computador"))
        compare(focusable(controlsOf(row("Seu nome"))[0]).text, "Vera Maria")
        services.tell(["hostname", "refuse"])
        ignoreWarning(/The name was refused/)
        change("Nome deste computador", "Outro")
        tryVerify(() => messages().includes("O nome do computador não mudou"))
        compare(focusable(controlsOf(row("Nome deste computador"))[0]).text, "Barco")
        services.tell(["accounts", "accept"])
        services.tell(["hostname", "accept"])
        change("Seu nome", "Visitante")
        tryCompare(Accounts.own, "name", "Visitante")
        AccountPreferences.face = ""
    }

    function test_password() {
        const change = (present, ...next) => {
            open("user")
            button(row("Senha"))
            keyClick(Qt.Key_Space)
            accept(present)
            compare(dialog().title, "Nova senha")
            accept(next[0])
            compare(dialog().title, "Repita para confirmar")
            // Nothing that was written before is in the field.
            compare(focused().text, "")
            compare(focused().echoMode, TextInput.Password)
            for (const again of next.slice(1)) {
                accept(again)
            }
        }
        change("onda verde", "vela ao vento 9", "vela ao vento 9")
        tryVerify(() => messages().includes("A senha atual não está certa. Nada mudou"))
        change("onda azul", "mar", "mar")
        tryVerify(() => messages().includes("A senha nova é curta demais para este computador. Nada mudou"))
        change("onda azul", "vela ao vento 9", "vela ao mar")
        verify(messages().includes("Não está igual ao anterior"))
        keyClick(Qt.Key_A, Qt.ControlModifier)
        accept("vela ao vento 9")
        tryVerify(() => messages().includes("Senha trocada"))
        change("vela ao vento 9", "onda azul", "onda azul")
        tryVerify(() => messages().includes("Senha trocada") && !PasswordChange.busy)
        // Giving up in the middle changes nothing.
        button(row("Senha"))
        keyClick(Qt.Key_Space)
        tryVerify(() => dialog() !== undefined)
        keyClick(Qt.Key_Escape)
        tryVerify(() => dialog() === undefined)
        verify(!PasswordChange.busy)
    }

    function test_otherAccounts() {
        open("user")
        const people = () => rowsOf(page()).filter(line => line.row.face !== undefined).map(line => [line.title, line.row.note])
        compare(people(), [["Marina Prado", "Entra com senha"]])
        const add = () => {
            button(row("Nova conta"))
            keyClick(Qt.Key_Space)
        }
        add()
        accept("marina prado")
        verify(messages().includes("Já existe uma conta com esse nome"))
        keyClick(Qt.Key_A, Qt.ControlModifier)
        accept("Bento Farol")
        compare(dialog().title, "Senha de Bento Farol")
        verify(messages().includes("O nome para entrar será “bento”."))
        accept("areia fina 3")
        accept("areia fina 3")
        tryVerify(() => people().length === 2)
        tryCompare(people()[0], 1, "Entra com senha")
        tryVerify(() => messages().includes("Conta de Bento Farol criada"))

        // One that nobody can enter yet.
        services.tell(["accounts", "add", "1701", "ana", "Ana Lua", "", "locked"])
        tryVerify(() => people().length === 3)
        compare(people()[0], ["Ana Lua", "Não entra: ainda não tem senha, ou foi fechada"])
        button(row("Ana Lua"), "Criar senha")
        keyClick(Qt.Key_Space)
        accept("vento leste 5")
        accept("vento leste 5")
        tryVerify(() => people()[0][1] === "Entra com senha")

        const remove = (name, withFiles, confirmed) => {
            const control = controlsOf(row(name)).pop()
            focusOn(control)
            compare(reader.read(focusable(control)).name, `Remover ${name}`)
            keyClick(Qt.Key_Space)
            tryVerify(() => dialog() !== undefined)
            compare(dialog().title, `Remover ${name}?`)
            const files = descendants(dialog().contentItem, item => item instanceof Switch)[0]
            // Unless the person says so, what is theirs stays.
            verify(!files.checked)
            if (withFiles) {
                files.forceActiveFocus(Qt.TabFocusReason)
                keyClick(Qt.Key_Space)
                verify(reader.read(files).checked)
            }
            const [answer] = descendants(dialog(), item => item.text === (confirmed ? "Remover" : "Cancelar"))
            verify(answer)
            mouseClick(answer)
            tryVerify(() => dialog() === undefined)
        }
        remove("Ana Lua", false, false)
        wait(100)
        compare(people().length, 3)
        remove("Ana Lua", true, true)
        tryVerify(() => people().length === 2)
        remove("Bento Farol", false, true)
        tryVerify(() => people().length === 1)
    }

    function test_withoutTheAccounts() {
        services.tell(["accounts", "stop"])
        open("user")
        // It ends by itself after a while, and what it told is still true. Nobody promises more than that.
        ignoreWarning(/was refused/)
        focusOn(controlsOf(row("Seu nome"))[0])
        type("x")
        keyClick(Qt.Key_Return)
        tryVerify(() => messages().includes("O sistema não aceitou a mudança"))
        services.tell(["accounts", "start"])
        // Without a lock nobody changes: what is open would be there for whoever comes next.
        compare(row("Trocar de conta").note, "Esta sessão não tem tela de bloqueio")
        verify(!focusable(controlsOf(row("Trocar de conta"))[0])?.enabled)
        samples.forget()
        button(row("Sair da conta"))
        keyClick(Qt.Key_Space)
        compare(samples.asked, ["leave"])
    }

    function test_facts() {
        open("about")
        const facts = rowsOf(page()).map(line => [line.title, controlsOf(line)[0]?.value])
        const wanted = { "Versão": System.version, "Nome": ComputerName.name, "Estilo": "Ilhas", "Sistema": System.product,
            "Núcleos do processador": System.processors, "Áreas de trabalho": "2" }
        for (const [title, value] of Object.entries(wanted)) {
            compare(String(facts.find(fact => fact[0] === title)?.[1]), value, title)
        }
    }

    // Spec 0046: each sound can be heard and turned off.
    function test_soundsOfTheSystem() {
        open("sound")
        const [listen, option] = controlsOf(row("Uma janela abre"))
        compare([listen.kind, option.kind], ["action", "switch"])
        compare(reader.read(focusable(option)).name, "Uma janela abre")
        flip("Uma janela abre")
        compare(Sound.silenced, ["open"])
        flip("Um aparelho Bluetooth conecta ou sai")
        compare(Sound.silenced, ["link", "open", "unlink"])
        // Without any of them there is nothing to choose.
        flip("Tocar sons")
        verify(!toggleOf("Uma janela abre").enabled)
        flip("Tocar sons")
        verify(toggleOf("Uma janela abre").enabled)
        flip("Uma janela abre")
        flip("Um aparelho Bluetooth conecta ou sai")
        compare(Sound.silenced, [])
        // Nobody would hear it, and here it says why.
        services.pactl(["set-sink-volume", "@DEFAULT_SINK@", "0%"])
        tryVerify(() => row("Tocar sons").row.note === "O volume está em 0%")
        verify(!focusable(controlsOf(row("Uma janela abre"))[0]).enabled)
        services.pactl(["set-sink-volume", "@DEFAULT_SINK@", "60%"])
        tryVerify(() => row("Tocar sons").row.note !== "O volume está em 0%")
    }

    // Who created Orla, and its page, which opens in the browser that the person chose.
    function test_credits() {
        open("about")
        compare(controlsOf(row("Criado por"))[0].value, "Steiner")
        const project = row("Projeto no GitHub")
        compare(project.note, "github.com/steinercodes/orla-desktop")
        compare(reader.read(focusable(controlsOf(project)[0])).name, "Abrir")
        button(project)
        keyClick(Qt.Key_Space)
        tryVerify(() => samples.contentOf(samples.file(".opened")).trim() === "https://github.com/steinercodes/orla-desktop")
    }

    // What stays in memory is the same after many changes of section.
    function test_pagesStay() {
        const pages = {}
        for (const section of sections) {
            pages[section] = open(section)
        }
        for (const section of sections) {
            compare(open(section), pages[section])
        }
    }
}
