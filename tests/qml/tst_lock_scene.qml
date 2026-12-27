pragma ComponentBehavior: Bound
import QtQuick
import QtTest
import Orla
import "../../src/lock/package/contents/lockscreen"
import "../../src/lock/package/contents/lockscreen/scene"

TestCase {
    id: test

    property var fixture: null
    readonly property var system: fixture?.system ?? null
    readonly property LockSession session: fixture?.session ?? null
    readonly property LockScene scene: fixture?.scene ?? null
    readonly property FakeSession told: fixture?.told ?? null

    name: "LockScene"
    width: 1440
    height: 900
    visible: true
    when: windowShown

    component Fixture: FocusScope {
        property alias system: system
        property alias session: session
        property alias scene: scene
        property alias told: told
        property var preferences

        FakeAuthenticator { id: system }
        FakeSession { id: told }
        LockSession {
            id: session

            authenticator: system
            minimumFailureGap: 50
        }
        LockScene {
            id: scene

            anchors.fill: parent
            focus: true
            session: session
            userName: "Visitante Silva"
            preferences: parent.preferences
            now: new Date(2026, 11, 22, 9, 41)
            told: told
        }
    }

    Component { id: fixtures; Fixture {} }
    Component { id: clipboards; TextInput {} }

    function init() {
        width = 1440
        height = 900
        open({})
        reader.read(scene) // Turns accessibility on, as an assistive program would.
    }

    function open(changes) {
        if (fixture) {
            fixture.destroy()
        }
        fixture = createTemporaryObject(fixtures, test, {
            width: test.width, height: test.height, preferences: Object.assign({
                Wallpaper: "", Blur: 0, Clock: "center", Hours24: true, Dark: false, Accent: "mare", CustomAccent: "",
                Font: "onest", TextScale: 100, HighContrast: false, ReducedMotion: true, PowerSaving: false
            }, changes)
        })
        scene.forceActiveFocus()
        waitForRendering(scene)
    }

    function cleanup() {
        fixture = null
    }

    function openQuestion() {
        keyClick(Qt.Key_Space)
        system.ask("Password: ", true)
        waitForRendering(scene)
    }

    // Every item that a screen reader would meet, in the order of the scene.
    function readable(item = scene, found = []) {
        if (!item.visible || item.opacity === 0) {
            return found
        }
        if (item.Accessible.role !== Accessible.NoRole && item.Accessible.role !== undefined && !item.Accessible.ignored) {
            found.push(item)
        }
        for (const child of item.children) {
            readable(child, found)
        }
        return found
    }

    function descendants(item, condition) {
        return [].concat(...Array.from(item.children, child => [...(condition(child) ? [child] : []), ...descendants(child, condition)]))
    }
    function named(name) {
        return readable().find(item => item.Accessible.name === name) ?? null
    }

    function field(item = scene) {
        for (const child of item.children) {
            const found = child instanceof TextInput ? child : field(child)
            if (found) {
                return found
            }
        }
        return null
    }

    function allText(item = scene, found = []) {
        if (item.visible && item.opacity > 0) {
            if (item instanceof Text && item.text !== "") {
                found.push(item)
            }
            for (const child of item.children) {
                allText(child, found)
            }
        }
        return found
    }

    function test_first_letter_is_part_of_the_password() {
        keyClick("m")
        verify(session.opened)
        compare(session.draft, "m")
        for (const letter of "ares") {
            keyClick(letter)
        }
        compare(session.draft, "mares")
        compare(field().echoMode, TextInput.Password)
    }

    function test_keys_that_only_open_data() {
        return [{ key: Qt.Key_Space }, { key: Qt.Key_Return }, { key: Qt.Key_Up }]
    }
    function test_keys_that_only_open(data) {
        keyClick(data.key)
        verify(session.opened)
        compare(session.draft, "")
    }

    function test_keys_that_do_nothing_data() {
        return [{ key: Qt.Key_Shift }, { key: Qt.Key_Control }, { key: Qt.Key_Alt }, { key: Qt.Key_Meta },
                { key: Qt.Key_CapsLock }]
    }
    function test_keys_that_do_nothing(data) {
        keyClick(data.key)
        verify(!session.opened)
    }

    function test_pointer_opens() {
        mouseClick(scene, 700, 300)
        verify(session.opened)
    }

    function test_short_drag_does_not_open_and_a_long_one_does() {
        mouseDrag(scene, 700, 600, 0, -40)
        verify(!session.opened)
        mouseDrag(scene, 700, 600, 0, -200)
        verify(session.opened)
    }

    function test_escape_returns_and_forgets() {
        openQuestion()
        keyClick("m")
        keyClick(Qt.Key_Escape)
        verify(!session.opened)
        compare(session.draft, "")
        keyClick("a")
        compare(session.draft, "a")
    }

    // Only the keyboard: from the field through every control and back.
    function test_keyboard_reaches_everything_in_order() {
        openQuestion()
        const visited = []
        for (let step = 0; step < 6; step++) {
            const focused = scene.Window.activeFocusItem
            visited.push(focused === field() ? "campo" : reader.read(focused).name)
            keyClick(Qt.Key_Tab)
        }
        compare(visited, ["campo", "Mostrar senha", "Entrar", "Esqueci minha senha", "Acessibilidade", "campo"])
    }

    function test_password_can_be_seen_and_hides_again() {
        openQuestion()
        keyClick("m")
        keyClick(Qt.Key_Tab)
        keyClick(Qt.Key_Space)
        compare(field().echoMode, TextInput.Normal)
        verify(named("Esconder senha"))
        session.submit()
        tryCompare(system, "answers", ["m"])
        system.failed(0, null)
        system.ask("Password: ", true)
        compare(field().echoMode, TextInput.Password)
    }

    function test_password_does_not_reach_the_clipboard() {
        const clipboard = createTemporaryObject(clipboards, test, { text: "anterior" })
        clipboard.selectAll()
        clipboard.copy()
        openQuestion()
        keyClick("m")
        keyClick(Qt.Key_Tab)
        keyClick(Qt.Key_Space)
        field().forceActiveFocus()
        keyClick("a", Qt.ControlModifier)
        keyClick("c", Qt.ControlModifier)
        keyClick("x", Qt.ControlModifier)
        clipboard.selectAll()
        clipboard.paste()
        compare(clipboard.text, "anterior")
        compare(session.draft, "m")
    }

    // Nor the other way: who is at the locked screen would read it with the eye.
    function test_what_was_copied_does_not_come_in() {
        const clipboard = createTemporaryObject(clipboards, test, { text: "recado da sessão" })
        clipboard.selectAll()
        clipboard.copy()
        openQuestion()
        keyClick("m")
        keyClick("v", Qt.ControlModifier)
        keyClick(Qt.Key_Insert, Qt.ShiftModifier)
        keySequence(StandardKey.Paste)
        mouseClick(field(), 5, 5, Qt.MiddleButton)
        compare(session.draft, "m")
        verify(field().activeFocus)
    }

    function test_assistive_programs_know_the_field_but_not_the_password() {
        openQuestion()
        for (const letter of "maresia42") {
            keyClick(letter)
        }
        for (const revealed of [false, true]) {
            const seen = JSON.stringify(reader.read(field()))
            compare(seen.includes("maresia"), revealed, seen)
            verify(seen.includes("Digite sua senha"), seen)
            verify(named("Senha"))
            named("Mostrar senha")?.clicked()
        }
    }

    function test_letters_of_shortcuts_are_not_typed() {
        openQuestion()
        keyClick("j", Qt.MetaModifier)
        compare(session.draft, "")
    }

    function test_caps_lock_is_reported() {
        openQuestion()
        verify(!named("Caps Lock está ligado"))
        keyClick("M", Qt.ShiftModifier)
        verify(!named("Caps Lock está ligado"))
        keyClick("M")
        verify(named("Caps Lock está ligado"))
        keyClick("a")
        verify(!named("Caps Lock está ligado"))
    }

    function test_wrong_answer_is_told_and_the_field_is_ready() {
        openQuestion()
        keyClick("m")
        keyClick(Qt.Key_Return)
        tryCompare(system, "answers", ["m"])
        compare(named("Verificando…").enabled, false)
        system.failed(0, null)
        system.ask("Password: ", true)
        verify(named("Senha incorreta. Tente de novo"))
        compare(field().text, "")
        keyClick("a")
        compare(session.draft, "a")
    }

    function test_message_of_the_system_is_plain_text() {
        openQuestion()
        system.errorMessage = "<b>Conta</b> bloqueada"
        verify(allText().some(text => text.text === "<b>Conta</b> bloqueada" && text.textFormat === Text.PlainText))
    }

    // What the prototype invents only appears with a real source.
    function test_nothing_invented_is_shown() {
        const texts = allText().map(text => text.text)
        compare(texts, ["09:41", "Terça-feira, 22 de dezembro", "Clique, deslize ou pressione uma tecla"])
        verify(!named("Energia"))
        openQuestion()
        for (const text of allText().map(item => item.text)) {
            verify(!/1234|PIN|dica|restam/i.test(text), text)
        }
    }

    function test_accessibility_menu_works_with_the_keyboard() {
        openQuestion()
        named("Acessibilidade").forceActiveFocus()
        keyClick(Qt.Key_Return)
        compare(scene.Window.activeFocusItem.Accessible.name, "Texto maior")
        verify(named("Texto maior").Accessible.checkable && !named("Texto maior").Accessible.checked)
        keyClick(Qt.Key_Return)
        compare(Theme.textScale, 120)
        verify(named("Texto maior").Accessible.checked)
        keyClick(Qt.Key_Down)
        keyClick(Qt.Key_Return)
        verify(Theme.highContrast)
        verify(named("Alto contraste").Accessible.checked)
        compare(scene.Window.activeFocusItem.Accessible.name, "Alto contraste")
        keyClick(Qt.Key_Down)
        compare(scene.Window.activeFocusItem.Accessible.name, "Reduzir movimento")
        keyClick(Qt.Key_Down)
        compare(scene.Window.activeFocusItem.Accessible.name, "Texto maior")
        keyClick(Qt.Key_Up)
        compare(scene.Window.activeFocusItem.Accessible.name, "Reduzir movimento")
        keyClick(Qt.Key_Escape)
        compare(scene.menu, "")
        verify(session.opened)
        compare(scene.Window.activeFocusItem.Accessible.name, "Acessibilidade")
    }

    // What only the login screen has (spec 0024).
    SignalSpy { id: chosenAccount; target: test.scene; signalName: "accountChosen" }
    SignalSpy { id: chosenSession; target: test.scene; signalName: "sessionChosen" }

    function test_other_accounts() {
        const names = ["Marina Prado", "Bento", "Uma pessoa com um nome muito comprido", "Ana", "Rui", "Lia", "Vera", "Caio", "Iara"]
        width = 1024
        openQuestion()
        compare(descendants(scene, item => item instanceof AccountChip).length, 0)
        scene.accounts = names.map(name => ({ name: name, picture: "", login: name }))
        waitForRendering(scene)
        chosenAccount.clear()
        for (const name of names) {
            const chip = named(`Entrar como ${name}`)
            verify(chip, name)
            verify(chip.width <= 210)
            chip.forceActiveFocus(Qt.TabFocusReason)
            // The keyboard brings it into view, before the buttons of the other corner.
            const place = chip.mapToItem(scene, 0, 0)
            verify(place.x >= 23 && place.x + chip.width <= named("Acessibilidade").mapToItem(scene, 0, 0).x, `${name}: ${place}`)
            keyClick(Qt.Key_Return)
        }
        compare(chosenAccount.count, names.length)
        compare(chosenAccount.signalArguments[1][0].login, "Bento")
    }
    function test_sessions() {
        openQuestion()
        scene.sessions = [{ id: "orla", name: "Orla" }]
        scene.chosenSession = "orla"
        verify(!readable().some(item => item.Accessible.name.startsWith("Sessão")))
        scene.sessions = [{ id: "gnome", name: "GNOME" }, { id: "orla", name: "Orla" }]
        chosenSession.clear()
        const button = named("Sessão: Orla")
        button.forceActiveFocus(Qt.TabFocusReason)
        keyClick(Qt.Key_Return)
        compare(scene.menu, "session")
        verify(named("Orla").Accessible.checkable && named("Orla").Accessible.checked)
        verify(named("GNOME").Accessible.checkable && !named("GNOME").Accessible.checked)
        compare(scene.Window.activeFocusItem.Accessible.name, "GNOME")
        keyClick(Qt.Key_Escape)
        compare(scene.Window.activeFocusItem, button)
        keyClick(Qt.Key_Return)
        keyClick(Qt.Key_Return)
        compare(chosenSession.signalArguments[0][0], "gnome")
        // Back to where the person writes.
        compare(scene.menu, "")
        verify(field().activeFocus)
    }
    function test_nothing_to_choose_while_the_session_opens() {
        openQuestion()
        scene.accounts = [{ name: "Marina", picture: "" }]
        scene.sessions = [{ id: "gnome", name: "GNOME" }, { id: "orla", name: "Orla" }]
        scene.notice = "Abrindo sua sessão…"
        const left = readable().map(item => item.Accessible.name)
        verify(left.includes("Abrindo sua sessão…"))
        for (const gone of ["Senha", "Entrar", "Entrar como Marina", "Acessibilidade", "Digite sua senha"]) {
            verify(!left.includes(gone), gone)
        }
        keyClick(Qt.Key_Escape)
        verify(session.opened)
        scene.notice = ""
        verify(readable().some(item => item.Accessible.name === "Entrar"))
    }
    function test_account_without_a_password() {
        session.confirmsEntrance = true
        keyClick(Qt.Key_Space)
        system.succeeded()
        waitForRendering(scene)
        const button = named("Entrar")
        verify(button.activeFocus)
        verify(!field().visible)
        verify(!readable().some(item => item.Accessible.name === "Esqueci minha senha"))
        unlock.target = session
        unlock.clear()
        keyClick(Qt.Key_Return)
        compare(unlock.count, 1)
    }
    SignalSpy { id: unlock; signalName: "unlocked" }
    function test_picture_of_the_person() {
        const face = () => descendants(scene, item => item instanceof AccountFace)[0]
        openQuestion()
        compare(face().symbol, "")
        open({ FaceSymbol: "fSail", FaceAccent: "coral", FacePicture: "" })
        openQuestion()
        compare(face().symbol, "fSail")
        verify(Qt.colorEqual(face().color, Theme.accents.coral.light))
        open({ FaceSymbol: "", FaceAccent: "mare", FacePicture: Qt.resolvedUrl("../../design/img/serra-l.jpg").toString() })
        openQuestion()
        tryVerify(() => face().pictured)
    }

    function test_high_contrast_has_a_plain_background() {
        open({ HighContrast: true })
        openQuestion()
        const image = grabImage(scene)
        for (const [x, y] of [[20, 20], [1400, 100], [20, 880], [720, 880]]) {
            compare(image.pixel(x, y), "#0a1114")
        }
    }

    function test_motion_can_be_turned_off() {
        openQuestion()
        // Reduced motion is on in these tests: the stage is in its place at once.
        const question = named("Digite sua senha")
        const first = question.mapToItem(scene, 0, 0).y
        wait(200)
        compare(question.mapToItem(scene, 0, 0).y, first)
    }

    function sampleNotices(count) {
        return Array.from({ length: count }, (_, index) => (
            { id: "n" + index, title: "Correio " + index, body: "Novo aviso", moment: "agora", own: "notices", picture: "" }))
    }
    function sampleMedia() {
        return { title: "Maré alta", by: "Duna", playing: true, next: true, previous: false }
    }
    function texts() {
        return allText().map(text => text.text)
    }

    function test_clocks_data() {
        return [
            { tag: "center", clock: "center", hours24: true, texts: ["09:41", "Terça-feira, 22 de dezembro"] },
            { tag: "center in 12 hours", clock: "center", hours24: false, texts: ["9:41 AM", "Terça-feira, 22 de dezembro"] },
            { tag: "stacked", clock: "stacked", hours24: true, texts: ["Terça-feira, 22 de dezembro", "09\n41"] },
            { tag: "stacked in 12 hours", clock: "stacked", hours24: false, texts: ["Terça-feira, 22 de dezembro", "09\n41"] },
            { tag: "corner", clock: "corner", hours24: true, texts: ["09:41", "Terça-feira, 22 de dezembro"] },
            { tag: "hands", clock: "hands", hours24: true, texts: ["Terça-feira, 22 de dezembro"] },
            { tag: "unknown", clock: "sundial", hours24: true, texts: ["09:41", "Terça-feira, 22 de dezembro"] }
        ]
    }
    function test_clocks(data) {
        open({ Clock: data.clock, Hours24: data.hours24 })
        compare(texts().slice(0, data.texts.length), data.texts)
        const time = data.hours24 ? "09:41" : "9:41 AM"
        const clock = named(time + ". Terça-feira, 22 de dezembro")
        verify(clock)
        const middle = clock.mapToItem(scene, clock.width / 2, 0).x
        verify(data.clock === "corner" ? middle < width / 2 : Math.abs(middle - width / 2) <= 1, middle)
    }

    function test_cards_have_the_places_of_the_design_data() {
        return [
            { tag: "one notice", notices: 1, unread: 1, next: false, media: false, shown: 1, more: "" },
            { tag: "all of them", notices: 4, unread: 4, next: false, media: false, shown: 4, more: "" },
            { tag: "one more", notices: 4, unread: 5, next: false, media: false, shown: 4, more: "e mais 1 aviso" },
            { tag: "with an event and music", notices: 4, unread: 7, next: true, media: true, shown: 2, more: "e mais 5 avisos" },
            { tag: "event and music", notices: 0, unread: 0, next: true, media: true, shown: 0, more: "" }
        ]
    }
    function test_cards_have_the_places_of_the_design(data) {
        told.notices = sampleNotices(data.notices)
        told.unread = data.unread
        told.next = data.next ? { title: "Dentista", when: "Hoje, às 15:00" } : {}
        told.media = data.media ? sampleMedia() : {}
        waitForRendering(scene)
        const shown = texts()
        compare(shown.filter(text => text.startsWith("Correio")).length, data.shown)
        compare(shown.find(text => text.startsWith("e mais")) ?? "", data.more)
        compare(shown.includes("Dentista"), data.next)
        compare(shown.includes("Maré alta"), data.media)
    }

    // As tests/visual/make_lock_reference.py measured them in the prototype.
    function test_places_of_the_prototype_data() {
        return Object.keys(lockMeasures).map(key => {
            const [clock, state, size] = key.split(" "), [width, height] = size.split("x").map(Number)
            return { tag: key, clock: clock, state: state, width: width, height: height }
        })
    }
    function test_places_of_the_prototype(data) {
        const wanted = lockMeasures[data.tag], different = []
        const boxOf = item => {
            const corner = item.mapToItem(scene, 0, 0)
            return [corner.x, corner.y, item.width, item.height]
        }
        // Up to one pixel in each of these: an x, a y, a width, a height, and the middle of both. A text of the prototype has the
        // box of its font, and one of Orla the box of its line: both have the same middle.
        const check = (what, item, expected, parts = "xywh") => {
            if (!item || !expected) {
                return void different.push(`${what}: ${item} in Orla, ${expected} in the prototype`)
            }
            const values = box => ({ x: box[0], y: box[1], w: box[2], h: box[3], m: box[0] + box[2] / 2, n: box[1] + box[3] / 2 })
            const found = values(boxOf(item)), right = values(expected)
            for (const part of parts) {
                if (Math.abs(found[part] - right[part]) > 1) {
                    different.push(`${what}: ${part} is ${found[part].toFixed(2)} and not ${right[part].toFixed(2)}`)
                }
            }
        }
        // The box of the lines, and not of the font.
        const label = text => {
            const found = allText().find(one => one.text === text)
            return found && (found.parent instanceof Label ? found.parent : found)
        }
        width = data.width
        height = data.height
        open({ Clock: data.clock })
        const full = data.state === "full"
        told.notices = sampleNotices(full ? 4 : ["notice", "menu"].includes(data.state) ? 1 : 0)
        told.unread = told.notices.length
        told.next = full ? { title: "Dentista", when: "Hoje, às 15:00" } : {}
        told.media = full ? sampleMedia() : {}
        told.actions = ["suspend", "restart", "turnOff"]
        scene.accounts = data.state === "people" ? lockPeople.map(name => ({ name: name, picture: "" })) : []
        waitForRendering(scene)

        const day = "Terça-feira, 22 de dezembro"
        check("the date", label(day), wanted.date, data.clock === "corner" ? "xnw" : "mnw")
        if (data.clock !== "hands") {
            const time = label(data.clock === "stacked" ? "09\n41" : "09:41")
            check("the time", time, wanted.time, data.clock === "corner" ? "xyh" : "ymh")
        }
        check("the tip", label("Clique, deslize ou pressione uma tecla"), wanted.tip, "mnw")
        check("the button of accessibility", named("Acessibilidade"), wanted.corner[0])
        check("the button of energy", named("Energia"), wanted.corner[1])
        const cards = descendants(scene, item => item instanceof LockCard && item.visible)
        // With little room, the prototype puts one thing over the other.
        if (cards.length === wanted.cards.length || data.height >= 800) {
            compare(cards.length, wanted.cards.length)
            cards.forEach((card, i) => check(`card ${i + 1}`, card, wanted.cards[i]))
        }
        if (data.state === "menu") {
            mouseClick(named("Energia"))
            waitForRendering(scene)
            check("the menu", descendants(scene, item => item instanceof LockMenu)[0], wanted.menu)
            for (const [i, name] of ["Suspender", "Reiniciar", "Desligar"].entries()) {
                check(name, named(name), wanted.entries[i])
            }
        }
        if (data.state === "people") {
            const chips = descendants(scene, item => item instanceof AccountChip)
            compare(chips.length, wanted.people.length)
            chips.forEach((chip, i) => {
                const [box, face, name] = wanted.people[i]
                check(`account ${i + 1}`, chip, box)
                check(`picture of the account ${i + 1}`, descendants(chip, item => item instanceof AccountFace)[0], face)
                check(`name of the account ${i + 1}`, descendants(chip, item => item instanceof Label)[0], name, "xnw")
            })
        }
        if (["auth", "people"].includes(data.state)) {
            openQuestion()
            check("the small time", label("09:41"), wanted.smallTime, "ymh")
            check("the small date", label(day), wanted.smallDate, "mnw")
            check("the picture", descendants(scene, item => item instanceof AccountFace)[0], wanted.picture)
            check("the greeting", label("Bom dia, Visitante"), wanted.greeting, "mnw")
            check("the message", label("Digite sua senha"), wanted.message, "mn")
            check("the button to enter", named("Entrar"), wanted.enter)
            check("the help", label("Esqueci minha senha"), wanted.help, "mn")
        }
        compare(different.join("\n"), "")
    }

    function test_texts_of_the_session_are_plain() {
        told.notices = [{ id: "n", title: "<b>Correio</b>", body: "<img src='x'>", moment: "agora" }]
        waitForRendering(scene)
        for (const text of ["<b>Correio</b>", "<img src='x'>"]) {
            verify(allText().some(item => item.text === text && item.textFormat === Text.PlainText), text)
        }
    }

    function test_notice_waits_for_the_password() {
        told.notices = sampleNotices(2)
        waitForRendering(scene)
        mouseClick(named("Correio 1, Novo aviso, agora"))
        verify(session.opened)
        compare(told.asked, ["notice:n1"])
        keyClick(Qt.Key_Escape)
        verify(!session.opened)
        compare(told.asked, ["notice:n1", "notice:"])
    }

    function test_music_obeys_without_the_password() {
        told.media = sampleMedia()
        waitForRendering(scene)
        mouseClick(named("Pausar"))
        mouseClick(named("Próxima"))
        verify(!named("Anterior").enabled)
        mouseClick(named("Maré alta, Duna"), 30, 10)
        compare(told.asked, ["media:toggle", "media:next"])
        verify(!session.opened)
    }

    function test_new_content_does_not_take_the_focus() {
        told.notices = sampleNotices(2)
        waitForRendering(scene)
        keyClick(Qt.Key_Tab)
        const focused = scene.Window.activeFocusItem
        compare(focused.Accessible.name, "Correio 0, Novo aviso, agora")
        told.notices = sampleNotices(2).map(notice => Object.assign(notice, { moment: "há 1 min" }))
        compare(scene.Window.activeFocusItem, focused)
        compare(focused.Accessible.name, "Correio 0, Novo aviso, há 1 min")
        keyClick(Qt.Key_Return)
        compare(told.asked, ["notice:n0"])
    }

    function test_indicators_are_named() {
        told.indicators = [{ symbol: "wifi", text: "", name: "Casa" }, { symbol: "", text: "82%", name: "Bateria em 82%" }]
        waitForRendering(scene)
        verify(named("Casa"))
        verify(texts().includes("82%"))
    }

    // The two that end the session ask first, and say what is lost.
    function test_energy_data() {
        return [
            { tag: "restart", entry: "Reiniciar", action: "restart", title: "Reiniciar o computador?" },
            { tag: "turn off", entry: "Desligar", action: "turnOff", title: "Desligar o computador?" }
        ]
    }
    function test_energy(data) {
        told.actions = ["suspend", "restart", "turnOff"]
        told.hasWindows = true
        waitForRendering(scene)
        mouseClick(named("Energia"))
        compare(scene.Window.activeFocusItem.Accessible.name, "Suspender")
        mouseClick(named(data.entry))
        waitForRendering(scene)
        verify(named(data.title))
        verify(texts().some(text => text.startsWith("As janelas abertas serão fechadas")))
        // The keyboard stays in the question.
        const visited = new Set()
        for (let step = 0; step < 4; ++step) {
            visited.add(scene.Window.activeFocusItem.text)
            keyClick(Qt.Key_Tab)
        }
        compare(Array.from(visited).sort(), ["Cancelar", data.entry])
        keyClick("a")
        verify(!session.opened)
        keyClick(Qt.Key_Escape)
        verify(!named(data.title))
        compare(told.asked, [])
        mouseClick(named("Energia"))
        mouseClick(named(data.entry))
        waitForRendering(scene)
        mouseClick(readable().filter(item => item.Accessible.name === data.entry).pop())
        compare(told.asked, [data.action])
        verify(!named(data.title))
    }

    function test_suspending_does_not_ask() {
        told.actions = ["suspend"]
        waitForRendering(scene)
        mouseClick(named("Energia"))
        mouseClick(named("Suspender"))
        compare(told.asked, ["suspend"])
        compare(scene.menu, "")
    }

    // The session tells it to every monitor.
    function test_trouble_appears_where_it_was_asked() {
        told.trouble = { number: 1, title: "O computador não pode ser reiniciado agora", text: "Atualização: gravando" }
        compare(scene.question, "")
        told.actions = ["restart"]
        waitForRendering(scene)
        mouseClick(named("Energia"))
        mouseClick(named("Reiniciar"))
        keyClick(Qt.Key_Return)
        compare(told.asked, ["restart"])
        told.trouble = { number: 2, title: "O computador não pode ser reiniciado agora", text: "Atualização: gravando" }
        waitForRendering(scene)
        verify(texts().includes("Atualização: gravando"))
        keyClick(Qt.Key_Return)
        compare(scene.question, "")
        compare(told.asked, ["restart"])
    }

    // Without the shell, or with a module that does not load.
    function test_password_does_not_need_the_session() {
        scene.told = null
        waitForRendering(scene)
        verify(!named("Energia"))
        openQuestion()
        keyClick("m")
        keyClick(Qt.Key_Return)
        tryCompare(system, "answers", ["m"])
    }

    function test_everything_fits_data() {
        const rows = []
        for (const [width, height] of [[1440, 900], [1280, 800], [1920, 1080], [2560, 1080], [1024, 600], [800, 480]]) {
            for (const scale of [85, 100, 135]) {
                for (const clock of ["center", "stacked", "corner", "hands"]) {
                    rows.push({ tag: `${clock} ${width}x${height} ${scale}%`, width: width, height: height, scale: scale, clock: clock })
                }
            }
        }
        return rows
    }
    function test_everything_fits(data) {
        width = data.width
        height = data.height
        open({ TextScale: data.scale, Clock: data.clock })
        told.notices = sampleNotices(4)
        told.unread = 9
        told.next = { title: "Dentista", when: "Hoje, às 15:00" }
        told.media = sampleMedia()
        told.actions = ["suspend", "restart", "turnOff"]
        // More than a lock has, as at a login.
        scene.accounts = [{ name: "Marina Prado", picture: "" }, { name: "Bento", picture: "" }]
        scene.sessions = [{ id: "gnome", name: "GNOME" }, { id: "orla", name: "Orla" }]
        waitForRendering(scene)
        for (const stage of ["clock", "question"]) {
            if (stage === "question") {
                openQuestion()
                keyClick("M") // Brings the longest set of lines: the warning too.
                waitForRendering(scene)
            }
            // The box of the lines: Qt gives a text the height of its font, which is larger for tight lines.
            const boxes = allText().map(text => {
                const label = text.parent instanceof Label ? text.parent : text
                const corner = label.mapToItem(scene, 0, 0)
                return { text: text.text, left: corner.x, top: corner.y, right: corner.x + label.width,
                         bottom: corner.y + label.height, truncated: text.truncated }
            })
            for (const box of boxes) {
                verify(box.left >= 0 && box.right <= width && box.top >= -1 && box.bottom <= height + 1,
                       `${stage}: ${JSON.stringify(box)}`)
                verify(!box.truncated, box.text)
            }
            for (const [index, box] of boxes.entries()) {
                for (const other of boxes.slice(index + 1)) {
                    const across = Math.min(box.right, other.right) - Math.max(box.left, other.left)
                    const down = Math.min(box.bottom, other.bottom) - Math.max(box.top, other.top)
                    verify(across <= 1 || down <= 1, `${stage}: "${box.text}" over "${other.text}"`)
                }
            }
            for (const control of readable().filter(item => item.activeFocusOnTab || item instanceof TextInput)) {
                const corner = control.mapToItem(scene, 0, 0)
                verify(corner.y >= 0 && corner.y + control.height <= height,
                       `${control.Accessible.name}: ${corner.y} + ${control.height}`)
            }
        }
    }
}
