import QtQuick
import QtQuick.Templates as T
import QtTest
import Orla
import Orla.App
import Orla.Files
import Orla.PlayerApp
import Orla.Services
import Orla.Settings

// Spec 0034: the window of the media over songs and videos that are only of this test, beside of the prototype, by
// keyboard, with the pointer, and as an assistive program reads it. What needs a compositor is in
// tests/shell/test_player.py.
TestCase {
    id: suite

    property var app: null
    // What is not where the prototype has it.
    property var different: []
    readonly property var songs: ["Farol", "Maré Baixa", "Sal e Sol", "Vento Sul"]
    readonly property var films: ["Maré Alta", "Travessia Noturna"]
    readonly property var names: [...songs, ...films]
    property var guests: []

    name: "Player"
    when: windowShown
    width: 200
    height: 200
    visible: true

    Component { id: windowType; Main {} }
    SignalSpy { id: failures; target: Player; signalName: "failed" }

    function initTestCase() {
        app = windowType.createObject(null)
        verify(app)
        app.requestActivate()
        tryCompare(app, "active", true)
        tryVerify(() => !Library.loading)
        compare(titles(), names)
        // The first one waits on the stage, and nothing plays by itself.
        compare(Player.track.title, "Farol")
        verify(!Player.playing)
        tryVerify(() => Sound.available)
    }
    function cleanupTestCase() {
        Player.pause()
        app.destroy()
    }
    function init() {
        // The ones about damaged files are expected.
        failOnWarning(/^(?!No audio device detected|qt.multimedia|Could not open media)/)
        Appearance.motion = false
        Appearance.theme = "light"
        Player.shuffled = false
        Player.repeats = false
        resize(860, 580)
        load("Farol", false)
        rest()
        failures.clear()
    }
    function cleanup() {
        while (overlay(MenuContent) !== undefined) {
            keyClick(Qt.Key_Escape)
            wait(20)
        }
        if (app.isFull) {
            app.setFull(false)
        }
        tryVerify(() => !FileOperations.busy)
        for (const folder of ["Músicas", "Vídeos"]) {
            for (const name of disk.names(folder)) {
                if (!names.includes(name.replace(/\.\w+$/, ""))) {
                    disk.remove(`${folder}/${name}`)
                }
            }
        }
        Library.look?.()
        // What was opened from another place stays, and the rest goes.
        tryVerify(() => titles().every(title => [...names, ...guests].includes(title)))
        clearMessage()
        Player.pause()
    }

    function titles() {
        return Array.from({ length: Library.count }, (_, row) => Library.track(row).title)
    }
    function load(title, plays) {
        const row = titles().indexOf(title)
        verify(row >= 0, `there is no "${title}" among ${titles()}`)
        Player.load(Library.track(row).url, plays)
    }
    // The keyboard at the window, and not at one of its buttons.
    function rest() {
        app.setFull(false)
        settle()
    }
    function resize(width, height) {
        app.width = width - 2 * Theme.frameSide
        app.height = height - Theme.frameTop - Theme.frameSide
        tryCompare(app.contentItem, "width", app.width)
        settle()
    }
    function button(text) {
        const found = descendants(app.contentItem, item => item.text === text && item.clicked !== undefined && !(item instanceof TrackItem))
        verify(found.length > 0, `there is no "${text}"`)
        return found[found.length - 1]
    }
    function row(title) {
        const found = all(TrackItem).find(one => one.text === title)
        verify(found, `there is no "${title}" among ${all(TrackItem).map(one => one.text)}`)
        return found
    }
    function settle() {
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
    function one(type) {
        const found = all(type)
        compare(found.length, 1, `only one ${type}`)
        return found[0]
    }
    function overlay(type) {
        const found = all(type)
        return found[found.length - 1]
    }
    function message() {
        const card = overlay(AppMessage)
        return card ? descendants(card, item => item instanceof Label)[0].text : ""
    }
    function clearMessage() {
        const card = overlay(AppMessage)
        if (card) {
            card.visible = false
        }
    }
    function menuNames() {
        const menu = overlay(MenuContent)
        verify(menu, `no menu, and the keyboard is at ${app.activeFocusItem}`)
        return descendants(menu, item => item instanceof MenuItemButton)
    }
    function pick(text) {
        const found = menuNames().find(item => item.text === text)
        verify(found, `no "${text}" in ${menuNames().map(item => item.text)}`)
        mouseClick(found)
        tryVerify(() => overlay(MenuContent) === undefined)
    }
    function place(item) {
        const at = item.mapToItem(app.contentItem, 0, 0)
        return [at.x + Theme.frameSide, at.y + Theme.frameTop, item.width, item.height]
    }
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
    // The size, the weight and the color of a text, and where it is.
    function checkLine(place, text, wanted, what) {
        const label = descendants(place, item => item instanceof Label && item.text === text)[0]
        if (!label) {
            different.push(`${what}: there is no "${text}"`)
            return
        }
        const found = words(label)
        const at = wanted[1]
        check([found[0], found[1] + found[3] / 2, found[2]], [at[0], at[1] + at[3] / 2, at[2]], what, [0, 1, 2])
        if (Math.abs(label.size - wanted[2]) > .1 || String(label.weight) !== wanted[3]) {
            different.push(`${what}: ${label.size}/${label.weight} and not ${wanted[2]}/${wanted[3]}`)
        }
        checkColor(label.color, wanted[4], what)
    }
    // On the glass of the frame, the quiet texts have more contrast than in the prototype (spec 0015).
    function onGlass(line) {
        return [...line.slice(0, 4), String(Theme.frameInk3).replace(/^#(..)(..)(..)$/, (_, ...parts) => `rgb(${parts.slice(0, 3).map(part => parseInt(part, 16)).join(", ")})`)]
    }
    function checkColor(found, wanted, what) {
        const [r, g, b] = wanted.match(/[\d.]+/g).map(Number)
        if ([found.r * 255 - r, found.g * 255 - g, found.b * 255 - b].some(part => Math.abs(part) > 1.5)) {
            different.push(`${what}: ${found} and not ${wanted}`)
        }
    }


    // R1: every part is where the prototype has it.
    function test_design_data() {
        return [
            { tag: "idle" }, { tag: "playing", plays: true }, { tag: "loading", waits: true }, { tag: "film", title: "Maré Alta" },
            { tag: "filmPlaying", title: "Maré Alta", plays: true }, { tag: "middle" }, { tag: "small" }, { tag: "wide" }
        ]
    }
    function test_design(data) {
        const wanted = prototype[data.tag]
        different = []
        resize(wanted.window[2], wanted.window[3])
        if (data.title) {
            load(data.title, false)
        }
        if (data.waits) {
            one(Stage).waits = true
        }
        if (data.plays) {
            Player.play()
            tryVerify(() => Player.position > 0)
        }
        settle()
        const isNarrow = !wanted.captions[0]
        const side = place(one(TrackSide))
        check([side[0] + side[2]], [wanted.side[0] + wanted.side[2]], "end of the side", [0])
        wanted.captions.filter(caption => caption).forEach(caption => checkLine(one(TrackSide), caption[0], onGlass(caption), caption[0]))
        const rows = all(TrackItem)
        compare(rows.length, wanted.tracks.length)
        wanted.tracks.forEach((track, index) => {
            const title = titles()[index]
            const item = row(title)
            check(place(item), track.place, title)
            compare(item.lit, track.current, title)
            const symbol = descendants(item, one => one instanceof Icon)[0]
            check(place(symbol), track.symbol, `symbol of ${title}`)
            compare(symbol.name, track.current && data.plays ? "vol" : films.includes(title) ? "video" : "music")
            if (track.name) {
                checkLine(item, title, track.name[1][2] > 105 ? asCut(item, track.name) : track.name, title)
                checkLine(item, track.length[0], onGlass(track.length), `length of ${title}`)
            }
        })
        if (!isNarrow) {
            check(place(button("Importar áudio")), wanted.bring[0], "import")
        }
        check(place(one(ContentSheet)), wanted.sheet, "sheet")
        check(place(one(Stage)), wanted.stage, "stage")
        compare(reader.read(one(Stage)).name, wanted.label)
        if (wanted.title) {
            checkLine(one(Stage), wanted.title[0][0], wanted.title[0], "title")
            checkLine(one(Stage), wanted.by[0], wanted.by, "who made it")
        }
        if (wanted.loading) {
            checkLine(one(Stage), wanted.loading[0], wanted.loading, "waiting")
        }
        compare(all(StartButton).length, wanted.big[0] ? 1 : 0)
        if (wanted.big[0]) {
            check(place(one(StartButton)), wanted.big[0], "big button")
            check(place(descendants(one(StartButton), item => item instanceof Icon)[0]), wanted.big[1], "symbol of the big button")
        }
        const bar = one(PlayerBar)
        check(place(bar), wanted.foot, "bar")
        if (!data.plays) {
            checkLine(bar, wanted.position[0], wanted.position, "position")
        }
        checkLine(bar, wanted.length[0], wanted.length, "length")
        const sliders = [...descendants(bar, item => item instanceof Slider), ...descendants(bar, item => item instanceof LevelSlider)]
            .filter((item, index, list) => list.indexOf(item) === index)
        const wantedSliders = wanted.sliders.filter(slider => slider)
        verify(sliders.length >= wantedSliders.length)
        check(place(sliders[0]), wantedSliders[0], "position slider", [0, 2])
        check([place(sliders[0])[1] + sliders[0].height / 2], [wantedSliders[0][1] + wantedSliders[0][3] / 2], "middle of the position slider", [0])
        if (wantedSliders[1]) {
            const volume = descendants(bar, item => item instanceof LevelSlider)[0]
            check(place(volume), wantedSliders[1], "volume slider", [0, 2])
        }
        for (const [text, area, symbol, color] of wanted.buttons) {
            const found = descendants(bar, item => item.text === text && item.clicked !== undefined)
            compare(found.length, area ? 1 : 0, text)
            if (area) {
                check(place(found[0]), area, text)
                const icon = descendants(found[0], item => item instanceof Icon)[0]
                check(place(icon), symbol, `symbol of ${text}`)
                if (text !== "Silenciar") {
                    checkColor(icon.iconColor, color, `color of ${text}`)
                }
            }
        }
        if (data.waits) {
            one(Stage).waits = Qt.binding(() => Player.loading)
        }
        compare(different.join("\n"), "")
    }
    // How much of a long name there is depends on each letter, so only where it begins counts.
    function asCut(place, name) {
        const label = descendants(place, item => item instanceof Label)[0]
        return label.truncated ? [name[0], [name[1][0], name[1][1], words(label)[2], name[1][3]], ...name.slice(2)] : name
    }

    // R1: nothing leaves its place with a long name, large letters and a length of hours.
    function test_longName() {
        const name = "Uma gravação com um nome tão comprido que não cabe inteiro em lugar nenhum desta janela"
        disk.copy("Downloads/Sem etiqueta.wav", `Músicas/${name}.wav`)
        tryVerify(() => titles().includes(name))
        load(name, false)
        for (const scale of [100, 135]) {
            Appearance.textScale = scale
            for (const [width, height] of [[860, 580], [400, 420]]) {
                resize(width, height)
                const stage = place(one(Stage))
                for (const label of descendants(app.contentItem, item => item instanceof Label && item.text !== "")) {
                    const at = place(label)
                    verify(at[0] >= 0 && at[0] + at[2] <= width + .5, `"${label.text}" at ${at} of ${width}, ${scale} %`)
                }
                const title = descendants(one(Stage), item => item instanceof Label)[0]
                verify(title.truncated)
                verify(place(title)[0] + title.width <= stage[0] + stage[2])
                const buttons = descendants(one(PlayerBar), item => item instanceof T.AbstractButton).map(place).sort((a, b) => a[0] - b[0])
                buttons.slice(1).forEach((at, index) => verify(at[0] >= buttons[index][0] + buttons[index][2] - .5, `buttons over each other at ${scale} %`))
            }
        }
        Appearance.textScale = 100
    }

    // R1: hours are told as hours.
    function test_lengthOfHours() {
        compare(DurationText.position(4205000), "1:10:05")
        compare(DurationText.position(0), "0:00")
        compare(DurationText.position(59999), "0:59")
    }

    // R2, R3: with the pointer.
    function test_pointer() {
        mouseClick(row("Maré Baixa"))
        compare(Player.track.title, "Maré Baixa")
        verify(Player.playing)
        compare(all(StartButton).length, 0)
        // The same one again is a pause.
        mouseClick(row("Maré Baixa"))
        verify(!Player.playing)
        // Twice, as on a file, only plays it.
        mouseDoubleClickSequence(row("Maré Baixa"))
        verify(Player.playing)
        Player.pause()
        mouseClick(one(StartButton))
        verify(Player.playing)
        mouseClick(button("Pausar"))
        verify(!Player.playing)
        mouseClick(button("Próxima"))
        compare(Player.track.title, "Sal e Sol")
        verify(Player.playing)
        mouseClick(button("Anterior"))
        compare(Player.track.title, "Maré Baixa")
        mouseClick(button("Ordem aleatória"))
        verify(Player.shuffled)
        mouseClick(button("Repetir"))
        verify(Player.repeats)
        mouseClick(button("Repetir"))
        verify(!Player.repeats)
    }

    // R4: where it plays.
    function test_position() {
        const slider = descendants(one(PlayerBar), item => item instanceof Slider)[0]
        tryVerify(() => Player.length > 80000)
        mouseClick(slider, slider.width / 2, slider.height / 2)
        tryVerify(() => Math.abs(Player.position - Player.length / 2) < 1500)
        verify(!Player.playing)
        // While the hand holds it, the numbers tell where it would go.
        mousePress(slider, slider.width / 2, slider.height / 2)
        mouseMove(slider, slider.width / 3, slider.height / 2, 20, Qt.LeftButton)
        mouseMove(slider, slider.width / 4, slider.height / 2, 20, Qt.LeftButton)
        const now = Player.position
        compare(DurationText.position(slider.value), descendants(one(PlayerBar), item => item instanceof Label)[0].text)
        verify(Math.abs(slider.value - Player.length / 4) < 2500, `${slider.value} of ${Player.length}`)
        compare(Player.position, now)
        mouseRelease(slider, slider.width / 4, slider.height / 2)
        tryVerify(() => Math.abs(Player.position - Player.length / 4) < 2500)
        // By keyboard, five seconds each time.
        slider.forceActiveFocus(Qt.TabFocusReason)
        const before = Player.position
        keyClick(Qt.Key_Right)
        tryVerify(() => Math.abs(Player.position - before - 5000) < 50)
        keyClick(Qt.Key_Left)
        keyClick(Qt.Key_Left)
        tryVerify(() => Math.abs(Player.position - before + 5000) < 50)
        const about = reader.read(slider)
        compare(about.name, "Posição")
        verify(/^\d+ .*de 1 minuto/.test(about.description), about.description)
    }

    // R4: the keys of the window.
    function test_keys() {
        keyClick(Qt.Key_Space)
        verify(Player.playing)
        keyClick(Qt.Key_Space)
        verify(!Player.playing)
        keyClick(Qt.Key_N)
        compare(Player.track.title, "Maré Baixa")
        keyClick(Qt.Key_P)
        compare(Player.track.title, "Farol")
        keyClick(Qt.Key_Space)
        tryVerify(() => Player.length > 80000)
        const before = Player.position
        keyClick(Qt.Key_Right)
        keyClick(Qt.Key_Right)
        tryVerify(() => Math.abs(Player.position - before - 10000) < 50)
        keyClick(Qt.Key_Left)
        tryVerify(() => Math.abs(Player.position - before - 5000) < 50)
        // Not with another key held, which belongs to the shell.
        keyClick(Qt.Key_N, Qt.ControlModifier)
        compare(Player.track.title, "Farol")
    }

    // R10: all of it without a pointer.
    function test_tab() {
        const found = []
        const seen = []
        for (let step = 0; step < 20; ++step) {
            keyClick(Qt.Key_Tab)
            const item = app.activeFocusItem
            verify(item.visualFocus !== false, `${item} has no ring`)
            const name = reader.read(item).name
            if (seen.includes(item)) {
                break
            }
            seen.push(item)
            found.push(name)
        }
        for (const name of ["Farol", "Importar áudio", "Posição", "Ordem aleatória", "Anterior", "Próxima", "Repetir", "Silenciar", "Volume"]) {
            verify(found.includes(name), `"${name}" is not among ${found}`)
        }
    }
    function test_listByKeyboard() {
        row("Farol").forceActiveFocus(Qt.TabFocusReason)
        keyClick(Qt.Key_Down)
        compare(app.activeFocusItem.text, "Maré Baixa")
        // Only the keyboard moved.
        compare(Player.track.title, "Farol")
        keyClick(Qt.Key_End)
        compare(app.activeFocusItem.text, "Travessia Noturna")
        verify(app.activeFocusItem.visualFocus)
        keyClick(Qt.Key_Home)
        keyClick(Qt.Key_Down)
        keyClick(Qt.Key_Return)
        compare(Player.track.title, "Maré Baixa")
        verify(Player.playing)
        keyClick(Qt.Key_Menu)
        compare(menuNames().map(item => item.text), ["Pausar", "Mostrar na pasta", "Propriedades"])
        pick("Pausar")
        verify(!Player.playing)
        compare(app.activeFocusItem.text, "Maré Baixa")
    }
    function test_menuOfTheStage() {
        const stage = one(Stage)
        mouseClick(stage, 60, 200, Qt.RightButton)
        compare(menuNames().map(item => item.text), ["Tocar", "Tela cheia"])
        pick("Tela cheia")
        tryVerify(() => app.isFull)
        keyClick(Qt.Key_Escape)
        tryVerify(() => !app.isFull)
        // What is not in a narrow window is there.
        resize(400, 420)
        mouseClick(stage, 60, 200, Qt.RightButton)
        compare(menuNames().map(item => item.text), ["Tocar", "Tela cheia", "Ordem aleatória", "Repetir", "Importar áudio"])
        pick("Repetir")
        verify(Player.repeats)
    }

    // R6: a video in the whole screen, with its buttons only when somebody needs them.
    function test_fullScreen() {
        load("Maré Alta", true)
        tryVerify(() => Player.position > 100)
        verify(Player.film)
        keyClick(Qt.Key_F)
        tryVerify(() => app.isFull)
        tryVerify(() => all(PlayerBar).length === 0, 5000)
        compare(all(TrackSide).length, 0)
        const stage = one(Stage)
        compare([stage.width, stage.height], [app.width, app.height])
        mouseMove(stage, 300, 100)
        mouseMove(stage, 310, 100)
        tryVerify(() => all(PlayerBar).length === 1)
        tryVerify(() => all(PlayerBar).length === 0, 5000)
        // Tab finds the buttons, and they stay while the keyboard is there.
        keyClick(Qt.Key_Tab)
        compare(all(PlayerBar).length, 1)
        verify(app.activeFocusItem.visualFocus)
        wait(Theme.mediaBarStay + 300)
        compare(all(PlayerBar).length, 1)
        keyClick(Qt.Key_Escape)
        tryVerify(() => !app.isFull)
        verify(Player.playing)
        // A pause shows them too.
        keyClick(Qt.Key_F11)
        tryVerify(() => all(PlayerBar).length === 0, 5000)
        keyClick(Qt.Key_Space)
        compare(all(PlayerBar).length, 1)
        keyClick(Qt.Key_F11)
        tryVerify(() => !app.isFull)
    }

    // R7: the volume is the one of the computer.
    function test_volume() {
        const bar = one(PlayerBar)
        Sound.volume = 40
        const level = descendants(bar, item => item instanceof LevelSlider)[0]
        tryCompare(level, "level", 40)
        mouseClick(level, level.width * .75, level.height / 2)
        tryVerify(() => Math.abs(Sound.volume - 75) <= 6)
        mouseClick(button("Silenciar"))
        tryVerify(() => Sound.muted)
        compare(level.level, 0)
        mouseClick(button("Ativar o som"))
        tryVerify(() => !Sound.muted)
        tryVerify(() => Math.abs(level.level - 75) <= 6)
    }

    // R8: files of another place.
    function test_bring() {
        app.bring([disk.url("Downloads/01 - De fora.ogg"), disk.url("Downloads/Alto.webm"), disk.url("Downloads/Texto.txt")])
        tryVerify(() => disk.names("Músicas").includes("01 - De fora.ogg") && disk.names("Vídeos").includes("Alto.webm"))
        tryVerify(() => titles().includes("Uma de fora") && titles().includes("Alto"))
        tryVerify(() => message() !== "")
        // Still in the place where they were.
        verify(disk.names("Downloads").includes("Alto.webm"))
        clearMessage()
        app.bring([disk.url("Músicas/01 - De fora.ogg")])
        compare(message(), "Já está na biblioteca")
        app.bring([disk.url("Downloads/Texto.txt")])
        compare(message(), "“Texto.txt” não pode ser tocado")
    }
    // Last, because the list keeps them.
    function test_zzOpen() {
        guests = ["Uma de fora", "Alto", "Estragada"]
        app.openFiles([disk.url("Downloads/01 - De fora.ogg")])
        compare(Player.track.title, "01 - De fora")
        verify(Player.playing)
        // With what is in it, as soon as somebody read it.
        tryCompare(Player.track, "title", "Uma de fora")
        tryVerify(() => titles().includes("Uma de fora"))
        app.openFiles([disk.url("Downloads/Texto.txt")])
        compare(message(), "“Texto.txt” não pode ser tocado")
        compare(Player.track.title, "Uma de fora")
        disk.copy("Downloads/Texto.txt", "Downloads/Outra.ogg")
        app.openFiles([disk.url("Downloads/Texto.txt"), disk.url("Downloads/Outra.ogg")])
        compare(message(), "Nenhum deles pode ser tocado")
        app.openFiles([disk.url("Downloads/Texto.txt"), disk.url("Downloads/Alto.webm")])
        compare(message(), "1 deles não pode ser tocado")
        compare(Player.track.title, "Alto")
    }
    // R9: a damaged one tells it, and the window goes on.
    function test_damaged() {
        disk.copy("Downloads/Texto.txt", "Músicas/Quebrada.mp3")
        tryVerify(() => titles().includes("Quebrada"))
        load("Quebrada", true)
        tryCompare(failures, "count", 1)
        compare(message(), "“Quebrada” não pode ser tocado")
        verify(!Player.playing)
        compare(all(StartButton).length, 1)
        keyClick(Qt.Key_N)
        compare(Player.track.title, "Sal e Sol")
    }

    // R10: what an assistive program reads.
    function test_reader() {
        load("Farol", true)
        const about = reader.read(row("Farol"))
        compare(about.name, "Farol")
        verify(/^Orla Sintetizador, 1 minuto e 31 segundos, Tocando$/.test(about.description), about.description)
        compare(reader.read(one(Stage)).name, "Ondas que seguem a música")
        compare(reader.read(button("Ordem aleatória")).checkable, true)
        compare(reader.read(button("Ordem aleatória")).checked, false)
        verify(reader.activate(button("Ordem aleatória")))
        verify(Player.shuffled)
        compare(reader.read(button("Ordem aleatória")).checked, true)
        verify(reader.activate(row("Sal e Sol")))
        compare(Player.track.title, "Sal e Sol")
        // The words of the buttons follow what happens.
        verify(reader.activate(button("Pausar")))
        verify(!Player.playing)
        load("Maré Alta", false)
        compare(reader.read(one(Stage)).name, "Vídeo Maré Alta")
    }

    // R11: each look of Orla, also without waves that move.
    function test_looks() {
        for (const theme of ["light", "dark"]) {
            Appearance.theme = theme
            settle()
            // The stage is the same in both.
            compare(String(descendants(one(Stage), item => item instanceof Label)[0].color), "#ffffff")
        }
        const waves = descendants(one(Stage), item => item instanceof Waves)[0]
        load("Farol", true)
        tryVerify(() => Player.position > 300)
        const before = Player.spectrum.phase
        wait(300)
        compare(Player.spectrum.phase, before)
        Appearance.motion = true
        tryVerify(() => Player.spectrum.phase !== before)
        verify(waves.visible)
        Appearance.motion = false
    }

    // Without a song, the window tells it (last: the folders are empty for a while).
    function test_zNothing() {
        const wanted = prototype.none
        different = []
        Player.pause()
        disk.rename("Músicas", "Guardadas")
        disk.rename("Vídeos", "Guardados")
        disk.makeFolder("Músicas")
        disk.makeFolder("Vídeos")
        tryCompare(Library, "count", 0, 8000)
        settle()
        wanted.captions.forEach(caption => checkLine(one(TrackSide), caption[0], onGlass(caption), caption[0]))
        compare(all(TrackItem).length, 0)
        compare(different.join("\n"), "")
        disk.remove("Músicas")
        disk.remove("Vídeos")
        disk.rename("Guardadas", "Músicas")
        disk.rename("Guardados", "Vídeos")
        tryCompare(Library, "count", 6, 8000)
    }
}
