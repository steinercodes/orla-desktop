import QtQuick
import QtTest
import Orla
import Orla.Services
import Orla.Settings
import Orla.Shell

// Spec 0016, R2, R3, R6 and R10: the quick panel and the meter, with a sound server of the test. In Portuguese, by
// keyboard, as an assistive program reads them, and with every size of text.
TestCase {
    id: suite

    readonly property var home: ["CheckBox: Wi-Fi", "Button: Opções de Wi-Fi", "CheckBox: Bluetooth", "Button: Opções de Bluetooth",
        "CheckBox: Modo escuro", "CheckBox: Não perturbe", "CheckBox: Luz noturna", "Button: Estilo", "Button: Silenciar", "Slider: Volume",
        "Button: Opções de som"]

    name: "Quick"
    when: windowShown
    width: 800
    height: 900
    visible: true

    AppearanceFollower {}

    Component { id: spyType; SignalSpy {} }
    Component { id: tileType; QuickTile { width: 170; text: "Wi-Fi"; symbol: "wifi" } }
    Component { id: panelType
        QuickContent {
            width: implicitWidth
            height: implicitHeight
            brightness: -1
            styleName: "Ilhas"
        }
    }
    Component { id: widgetType; MediaContent { width: Theme.widgetWidth; height: implicitHeight } }
    Component { id: meterType; MeterContent {} }
    Component { id: questionType; QuestionContent { width: implicitWidth; height: implicitHeight } }
    Component { id: passwordType; PasswordQuestion {} }
    Component { id: pairingType; PairingQuestion {} }
    Component { id: powerType; PowerQuestion {} }
    Component { id: displayType; DisplayQuestion {} }
    Component { id: permissionType; PermissionQuestion {} }
    Component { id: discType; DiscQuestion {} }
    Component { id: listsType; MenuLists { works: FileWorks {} } }
    property var questions: []
    Component { id: placeType; PanelPlace { width: 376; height: 300 } }

    function initTestCase() {
        Appearance.motion = false
        tryVerify(() => Sound.available && Network.available && Bluetooth.available, 10000)
    }
    function init() {
        services.pactl(["set-default-sink", "orla.speakers"])
        services.pactl(["set-sink-mute", "orla.speakers", "0"])
        services.pactl(["set-sink-volume", "orla.speakers", "60%"])
        services.pactl(["set-source-mute", "orla.microphone", "0"])
        tryCompare(Sound, "volume", 60)
        tryVerify(() => !Sound.muted && !Sound.inputMuted && Sound.output.id === "orla.speakers")
        mouseMove(suite, 5, height - 5)
    }
    function cleanup() {
        Appearance.textScale = 100
        Sound.amplified = false
    }

    function make(type, properties) {
        const item = createTemporaryObject(type, suite, properties || {})
        verify(item)
        waitForRendering(item)
        return item
    }
    // Nobody clicks on what was not drawn yet. Until then a control that just appeared is not in its place.
    function click(item, ...how) {
        waitForPolish(suite.Window.window)
        mouseClick(item, ...how)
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
    function named(item, name, role = "") {
        const [found] = descendants(item, child => reader.read(child).name === name && !child.Accessible.ignored
            && (role === "" || reader.read(child).role === role))
        verify(found, name)
        return found
    }
    function focused() {
        return reader.read(suite.Window.activeFocusItem)
    }
    // The names of what Tab goes through, once around.
    function tour(panel) {
        const names = []
        panel.forceActiveFocus()
        for (let i = 0; i < 40; ++i) {
            keyClick(Qt.Key_Tab)
            const name = focused().name
            if (names.includes(name)) {
                break
            }
            verify(suite.Window.activeFocusItem.visualFocus, name)
            names.push(name)
        }
        return names
    }

    // Found with the screen reader in the virtual machine (spec 0037).
    function test_tileOfAServiceThatAnswersLate() {
        const tile = createTemporaryObject(tileType, suite, { acts: false })
        compare(reader.read(tile.control).role, "StaticText")
        verify(reader.read(tile.control).readOnly)
        tile.acts = true
        compare(reader.read(tile.control).role, "CheckBox")
        verify(!reader.read(tile.control).readOnly)
    }
    function test_closingKeepsTheFocus() {
        const panel = createTemporaryObject(panelType, suite)
        panel.reset()
        panel.forceActiveFocus()
        const first = suite.Window.activeFocusItem
        const other = named(panel, "Modo escuro")
        other.forceActiveFocus()
        panel.clear()
        compare(suite.Window.activeFocusItem, other)
        panel.reset()
        compare(suite.Window.activeFocusItem, first)
    }
    function test_firstPage() {
        const panel = make(panelType)
        compare(reader.read(panel).role, "Dialog")
        compare(reader.read(panel).name, "Ajustes rápidos")
        const foot = ["StaticText: Bateria em 86%", "Button: Configurações", "Button: Desligar"]
        compare(outline(panel), [...home, ...foot])
        compare(tour(panel), [...home, ...foot.slice(1)].map(line => line.split(": ")[1]))
        // The monitor can change its brightness, and a program plays.
        panel.brightness = 40
        services.startPlayer(["title Aria", "artist Bach", 'set PlaybackStatus "Playing"'])
        tryCompare(Media, "title", "Aria")
        tryVerify(() => Media.playing)
        waitForRendering(panel)
        compare(outline(panel), [...home, "Slider: Brilho", "Grouping: O que está tocando", "Button: Aria", "Button: Anterior", "Button: Pausar",
            "Button: Próxima", ...foot])
        compare(reader.read(named(panel, "Aria")).description, "Bach")
        for (const [name, command] of [["Anterior", "Previous"], ["Pausar", "PlayPause"], ["Próxima", "Next"]]) {
            click(named(panel, name))
            compare(services.playerCommand(), command)
        }
        const raised = spyOn(panel, "playerRequested")
        click(named(panel, "Aria"))
        compare(raised.count, 1)
        services.tellPlayer(["leave"])
        tryVerify(() => !Media.available)
    }
    // Spec 0034, R9: the places are those of the prototype, from the corner of the widget.
    function test_mediaWidget() {
        const widget = make(widgetType)
        services.startPlayer(["title Maré alta", "artist Coral do Porto", 'set PlaybackStatus "Playing"'])
        tryVerify(() => Media.playing && Media.title === "Maré alta")
        waitForRendering(widget)
        compare(reader.read(widget).role, "Grouping")
        compare(reader.read(widget).name, "O que está tocando")
        compare(outline(widget), ["Button: Maré alta", "Button: Pausar", "Button: Próxima"])
        compare(reader.read(named(widget, "Maré alta")).description, "Coral do Porto")
        compare(widget.width, 236)
        fuzzyCompare(widget.height, 59.72, .5)
        for (const [name, x] of [["Pausar", 146], ["Próxima", 190]]) {
            const button = named(widget, name)
            const place = button.mapToItem(widget, 0, 0)
            fuzzyCompare(place.x, x, .5)
            fuzzyCompare(place.y, 12.86, .5)
            compare(button.width, 34)
            compare(button.height, 34)
        }
        for (const [text, y] of [["Maré alta", 11], ["Coral do Porto", 30.58]]) {
            const line = descendants(widget, item => item.text === text && item.leading !== undefined)[0]
            const place = line.mapToItem(widget, 0, 0)
            fuzzyCompare(place.x, 12, .5)
            fuzzyCompare(place.y, y, .5)
        }
        click(named(widget, "Pausar"))
        compare(services.playerCommand(), "PlayPause")
        tryVerify(() => !Media.playing)
        named(widget, "Tocar")
        click(named(widget, "Próxima"))
        compare(services.playerCommand(), "Next")
        const clicked = spyOn(widget, "clicked")
        click(named(widget, "Maré alta"))
        compare(clicked.count, 1)
        // A long name ends before the buttons, and a player may have nothing after this.
        services.tellPlayer(["title " + "Um título que não cabe ".repeat(4), "set CanGoNext false"])
        tryVerify(() => !named(widget, "Próxima").enabled)
        waitForRendering(widget)
        const title = descendants(widget, item => item.truncated === true)[0]
        verify(title)
        verify(title.mapToItem(widget, title.width, 0).x <= 136.5)
        fuzzyCompare(widget.height, 59.72, .5)
        services.tellPlayer(["leave"])
        tryVerify(() => !Media.available)
    }
    function test_tiles() {
        const panel = make(panelType)
        const dark = named(panel, "Modo escuro")
        verify(!reader.read(dark).checked)
        dark.forceActiveFocus(Qt.TabFocusReason)
        keyClick(Qt.Key_Space)
        tryVerify(() => Theme.dark)
        verify(reader.read(dark).checked)
        compare(reader.read(dark).description, "Ligado")
        keyClick(Qt.Key_Return)
        tryVerify(() => !Theme.dark)
        verify(!reader.read(dark).checked)
        const night = named(panel, "Luz noturna")
        click(night)
        tryVerify(() => reader.read(night).checked)
        compare(reader.read(night).description, "Tons quentes")
        verify(reader.activate(night))
        tryVerify(() => !reader.read(night).checked)
        const settings = spyOn(panel, "settingsRequested")
        click(named(panel, "Estilo"))
        click(named(panel, "Configurações"))
        compare(settings.signalArguments.map(one => [...one]), [["style", ""], ["", ""]])
    }
    function test_volume() {
        const panel = make(panelType)
        const slider = named(panel, "Volume")
        compare(slider.value, 60)
        slider.forceActiveFocus(Qt.TabFocusReason)
        keyClick(Qt.Key_Right)
        tryVerify(() => services.volumeOf("orla.speakers") === 61)
        keyClick(Qt.Key_PageDown)
        tryVerify(() => services.volumeOf("orla.speakers") === 51)
        // Another program moves it.
        services.pactl(["set-sink-volume", "orla.speakers", "30%"])
        tryCompare(slider, "value", 30)
        // With the pointer, to the middle.
        mousePress(slider, slider.width / 2, slider.height / 2)
        mouseMove(slider, slider.width / 2 + 2, slider.height / 2)
        mouseRelease(slider, slider.width / 2, slider.height / 2)
        tryVerify(() => Math.abs(services.volumeOf("orla.speakers") - 50) <= 1)
        click(named(panel, "Silenciar"))
        tryVerify(() => Sound.muted)
        compare(slider.value, 0)
        // Moving it turns the sound on again.
        keyClick(Qt.Key_Right)
        slider.forceActiveFocus(Qt.TabFocusReason)
        keyClick(Qt.Key_Right)
        tryVerify(() => !Sound.muted && services.volumeOf("orla.speakers") === 1)
    }
    // Spec 0044: above 100%, when the person wants it.
    function test_volumeAboveTheUsual() {
        const panel = make(panelType)
        const slider = named(panel, "Volume")
        compare([slider.to, slider.goesOn], [100, false])
        click(named(panel, "Opções de som"))
        const option = named(panel, "Volume acima de 100%")
        compare(option.Accessible.role, Accessible.CheckBox)
        verify(!reader.read(option).checked)
        click(option)
        tryVerify(() => reader.read(option).checked)
        verify(Sound.amplified)
        click(named(panel, "Voltar"))
        compare([slider.to, slider.goesOn, slider.value], [150, true, 60])
        // With the pointer it stops at the mark, and a bit after it goes on.
        mousePress(slider, slider.width / 2, slider.height / 2)
        mouseMove(slider, slider.markPosition - 6, slider.height / 2)
        mouseMove(slider, slider.markPosition + 2, slider.height / 2)
        compare(slider.value, 100)
        tryVerify(() => services.volumeOf("orla.speakers") === 100)
        mouseMove(slider, slider.width - 1, slider.height / 2)
        compare(slider.value, 150)
        mouseRelease(slider, slider.width - 1, slider.height / 2)
        tryVerify(() => services.volumeOf("orla.speakers") === 150)
        // Where it is released is where it was seen, also a bit beside the mark.
        for (const place of [slider.markPosition + 3, slider.markPosition - 3]) {
            mousePress(slider, slider.width / 2, slider.height / 2)
            mouseMove(slider, slider.markPosition - 20, slider.height / 2)
            mouseMove(slider, place, slider.height / 2)
            compare(slider.value, 100)
            mouseRelease(slider, place, slider.height / 2)
            compare(slider.value, 100)
            tryVerify(() => services.volumeOf("orla.speakers") === 100)
        }
        // By keyboard, every value.
        slider.forceActiveFocus(Qt.TabFocusReason)
        services.pactl(["set-sink-volume", "orla.speakers", "100%"])
        tryCompare(slider, "value", 100)
        keyClick(Qt.Key_Right)
        tryVerify(() => services.volumeOf("orla.speakers") === 101)
        compare(reader.read(slider).description, "101%")
        Sound.amplified = false
        tryVerify(() => services.volumeOf("orla.speakers") === 100)
        compare([slider.to, slider.value], [100, 100])
    }
    function test_brightness() {
        const panel = make(panelType, { brightness: 50 })
        const chosen = spyOn(panel, "brightnessChosen")
        const slider = named(panel, "Brilho")
        slider.forceActiveFocus(Qt.TabFocusReason)
        keyClick(Qt.Key_Left)
        compare(chosen.signalArguments[0][0], 49)
        keyClick(Qt.Key_Home)
        compare(chosen.signalArguments[1][0], 20)  // It never gets dark.
        panel.brightness = 80
        tryCompare(slider, "value", 80)
    }

    function test_pageOfTheSound() {
        services.play("Tocador")
        tryVerify(() => Sound.programList.length === 1)
        const panel = make(panelType)
        const settings = spyOn(panel, "settingsRequested")
        named(panel, "Opções de som").forceActiveFocus(Qt.TabFocusReason)
        keyClick(Qt.Key_Return)
        compare(focused().name, "Voltar")
        compare(outline(panel), ["Button: Voltar", "Heading: Som", "Grouping: Saída", "RadioButton: Alto-falantes (simulados)",
            "RadioButton: Monitor (simulado)", "CheckBox: Volume acima de 100%", "Grouping: Volume por aplicativo", "StaticText: Tocador", "Slider: Tocador",
            "StaticText: Avisos e sistema", "Slider: Avisos e sistema", "Grouping: Microfone", "CheckBox: Microfone (simulado)",
            "Slider: Microfone (simulado)", "Button: Ajustes de som"])
        verify(reader.read(named(panel, "Alto-falantes (simulados)")).checked)
        keyClick(Qt.Key_Tab)
        keyClick(Qt.Key_Tab)
        compare(focused().name, "Monitor (simulado)")
        keyClick(Qt.Key_Space)
        tryVerify(() => Sound.output.id === "orla.monitor")
        verify(reader.read(named(panel, "Monitor (simulado)")).checked)
        verify(!reader.read(named(panel, "Alto-falantes (simulados)")).checked)
        keyClick(Qt.Key_Tab)
        compare(focused().name, "Volume acima de 100%")
        // A program, by keyboard.
        keyClick(Qt.Key_Tab)
        compare(focused().name, "Tocador")
        keyClick(Qt.Key_End)
        tryVerify(() => Sound.programList[0].volume === 100)
        keyClick(Qt.Key_PageDown)
        tryVerify(() => Sound.programList[0].volume === 90)
        const microphone = named(panel, "Microfone (simulado)")
        click(microphone)
        tryVerify(() => Sound.inputMuted)
        compare(reader.read(microphone).description, "Desligado")
        verify(!reader.read(microphone).checked)
        click(microphone)
        tryVerify(() => !Sound.inputMuted)
        // A device that comes and goes.
        services.obey("add-output orla.headset Fone")
        tryVerify(() => outline(panel).includes("RadioButton: Fone"))
        services.obey("remove-output orla.headset")
        tryVerify(() => !outline(panel).includes("RadioButton: Fone"))
        click(named(panel, "Ajustes de som"))
        compare(settings.signalArguments[0][0], "sound")
        click(named(panel, "Voltar"))
        compare(panel.page, "")
        compare(focused().name, "Opções de som")
    }
    // The texts of the rows, with what an assistive program says about each one.
    function rowsOf(panel) {
        return descendants(panel, item => item instanceof QuickRow).map(row => [row.text, row.note, ...(row.locked ? ["locked"] : []),
            ...(row.action !== "" ? [row.action] : [])].join("; "))
    }
    function openPage(panel, name) {
        const button = named(panel, `Opções de ${name}`)
        button.forceActiveFocus(Qt.TabFocusReason)
        keyClick(Qt.Key_Return)
        compare(focused().name, "Voltar")
        waitForRendering(panel)
    }
    function setPace(milliseconds) {
        services.tell(["network", "pace", String(milliseconds)])
        services.tell(["bluetooth", "pace", String(milliseconds)])
    }

    function test_pageOfTheNetworks() {
        const panel = make(panelType)
        const settings = spyOn(panel, "settingsRequested")
        tryVerify(() => Network.current.name === "Orla-Casa")
        compare(reader.read(named(panel, "Wi-Fi")).description, "Orla-Casa")
        openPage(panel, "Wi-Fi")
        compare(rowsOf(panel), ["Orla-Casa; Conectada, 5 GHz; Sair", "Farol 5G; ; locked", "Café do Porto; Aberta", "Orla-Casa 2.4; ; locked",
            "Convidados; ; locked", "Vizinho do 302; ; locked"])
        compare(outline(panel), ["Button: Voltar", "Heading: Wi-Fi", "Button: Procurar", "Switch: Wi-Fi", "Grouping: Atual", "Button: Orla-Casa",
            "Button: Sair", "Grouping: Por perto", "Button: Farol 5G", "Button: Café do Porto", "Button: Orla-Casa 2.4", "Button: Convidados",
            "Button: Vizinho do 302", "Button: Ajustes de rede"])
        compare(reader.read(named(panel, "Farol 5G")).description, "Protegida por senha")
        compare(reader.read(named(panel, "Sair")).description, "Orla-Casa")
        compare(tour(panel), ["Procurar", "Wi-Fi", "Orla-Casa", "Sair", "Farol 5G", "Café do Porto", "Orla-Casa 2.4", "Convidados", "Vizinho do 302",
            "Ajustes de rede", "Voltar"])

        // Another one takes the place of the one in use, and each step is told.
        setPace(150)
        const joined = createTemporaryObject(spyType, suite, { target: Network, signalName: "joined" })
        click(named(panel, "Café do Porto"))
        tryVerify(() => rowsOf(panel)[0] === "Café do Porto; Conectando…; Cancelar")
        tryVerify(() => rowsOf(panel)[0] === "Café do Porto; Obtendo endereço…; Cancelar")
        verify(named(panel, "Aguarde"))
        tryVerify(() => rowsOf(panel)[0] === "Café do Porto; Conectada, 2,4 GHz; Sair")
        compare(joined.signalArguments[0][0], "Café do Porto")
        verify(rowsOf(panel).includes("Orla-Casa; Salva; locked"))
        // Giving up in the middle.
        click(named(panel, "Orla-Casa"))
        tryVerify(() => rowsOf(panel)[0].startsWith("Orla-Casa; ") && rowsOf(panel)[0].endsWith("Cancelar"))
        named(panel, "Cancelar").forceActiveFocus(Qt.TabFocusReason)
        keyClick(Qt.Key_Space)
        tryVerify(() => Network.current.id === "")
        verify(!outline(panel).includes("Grouping: Atual"))
        compare(joined.count, 1)
        setPace(30)
        click(named(panel, "Orla-Casa"))
        tryVerify(() => joined.count === 2)

        // The one in use leads to its page in the settings, and so does the foot to all of them.
        click(named(panel, "Orla-Casa"))
        click(named(panel, "Ajustes de rede"))
        compare(settings.signalArguments.map(one => [...one]), [["net", Network.current.id], ["net", ""]])

        // Off and on again.
        const all = named(panel, "Wi-Fi", "Switch")
        all.forceActiveFocus(Qt.TabFocusReason)
        keyClick(Qt.Key_Space)
        tryVerify(() => !Network.enabled)
        compare(outline(panel), ["Button: Voltar", "Heading: Wi-Fi", "Switch: Wi-Fi", "StaticText: Ligue para ver as redes por perto.", "Button: Ajustes de rede"])
        click(named(panel, "Voltar"))
        compare(focused().name, "Opções de Wi-Fi")
        const tile = named(panel, "Wi-Fi")
        compare(reader.read(tile).description, "Desligado")
        verify(!reader.read(tile).checked)
        click(tile)
        tryVerify(() => reader.read(tile).checked)
        services.tell(["network", "join", "Orla-Casa"])
        tryVerify(() => reader.read(tile).description === "Orla-Casa")
    }
    function test_pageOfTheDevices() {
        const panel = make(panelType)
        const settings = spyOn(panel, "settingsRequested")
        tryVerify(() => Bluetooth.deviceList.length > 0)
        compare(reader.read(named(panel, "Bluetooth")).description, "Nenhum conectado")
        openPage(panel, "Bluetooth")
        compare(rowsOf(panel)[0], "Fone Concha; Desconectado")
        setPace(150)
        const joined = createTemporaryObject(spyType, suite, { target: Bluetooth, signalName: "joined" })
        click(named(panel, "Fone Concha"))
        tryVerify(() => rowsOf(panel)[0] === "Fone Concha; Conectando…")
        tryVerify(() => rowsOf(panel)[0] === "Fone Concha; 82% de bateria; Desconectar")
        compare(joined.signalArguments[0][0], "Fone Concha")
        click(named(panel, "Fone Concha"))
        compare([...settings.signalArguments[0]], ["bt", Bluetooth.connected.id])

        setPace(30)
        named(panel, "Procurar").forceActiveFocus(Qt.TabFocusReason)
        keyClick(Qt.Key_Space)
        tryVerify(() => outline(panel).includes("Grouping: Procurando…"))
        tryVerify(() => rowsOf(panel).length === 8)
        compare(rowsOf(panel).slice(0, 4), ["Fone Concha; 82% de bateria; Desconectar", "Aparelho antigo; Aparelho", "Caixa Recife; Caixa de som",
            "Celular Gaivota; Celular"])
        Bluetooth.stopSearch()
        tryVerify(() => outline(panel).includes("Grouping: Por perto"))
        // One that asks nothing is paired and connected at once.
        click(named(panel, "Caixa Recife"))
        tryVerify(() => rowsOf(panel).includes("Caixa Recife; 55% de bateria; Desconectar"))
        tryCompare(Bluetooth, "connectedCount", 2)
        panel.page = ""
        compare(reader.read(named(panel, "Bluetooth")).description, "2 aparelhos")
        panel.page = "bt"
        waitForRendering(panel)
        for (const row of descendants(panel, item => item instanceof QuickRow).filter(row => row.on)) {
            click(named(row, "Desconectar"))
        }
        tryCompare(Bluetooth, "connectedCount", 0)
        Bluetooth.forget(Bluetooth.deviceList.find(device => device.name === "Caixa Recife").id)
        click(named(panel, "Bluetooth", "Switch"))
        tryVerify(() => !Bluetooth.enabled)
        tryVerify(() => outline(panel).includes("StaticText: Ligue para usar fones, caixas de som, mouse e teclado."))
        compare(rowsOf(panel), [])
        click(named(panel, "Bluetooth", "Switch"))
        tryVerify(() => Bluetooth.enabled)
    }
    // Another desktop uses the same machine, and its services come and go.
    function test_withoutTheSystem() {
        const panel = make(panelType)
        for (const [service, page, text] of [["network", "Wi-Fi", "O serviço de rede não está respondendo."],
                ["bluetooth", "Bluetooth", "Este computador não tem Bluetooth, ou o serviço não está respondendo."]]) {
            openPage(panel, page)
            services.tell([service, "stop"])
            tryVerify(() => !(service === "network" ? Network : Bluetooth).available)
            waitForRendering(panel)
            compare(outline(panel), ["Button: Voltar", `Heading: ${page}`, `StaticText: ${text}`, outline(panel).pop()])
            click(named(panel, "Voltar"))
            // Its tile says that, and does nothing.
            compare(reader.read(named(panel, page)).role, "StaticText")
            verify(!outline(panel).includes(`Button: Opções de ${page}`))
            services.tell([service, "start"])
            tryVerify(() => outline(panel).includes(`Button: Opções de ${page}`))
        }
        services.tell(["network", "save", "Orla-Casa", "WPA3"])
        services.tell(["network", "join", "Orla-Casa"])
        services.tell(["bluetooth", "put", "fone"])
        tryVerify(() => Network.current.name === "Orla-Casa")
        tryVerify(() => Bluetooth.deviceList.some(device => device.name === "Fone Concha"))
    }

    function cleanupTestCase() {
        questions.forEach(question => question.destroy())
    }
    function ask(type, values) {
        // It has to outlive its picture, which the end of the test function takes away.
        const asked = type.createObject(suite, values)
        questions.push(asked)
        const item = make(questionType, { question: asked })
        item.begin()
        return { item: item, asked: asked, accepted: spyOn(asked, "accepted"), refused: spyOn(asked, "refused") }
    }
    function pairing(kind, more) {
        return ask(pairingType, Object.assign({ kind: kind, device: "Farol 5G" }, more ?? {}))
    }
    function type(text) {
        for (const letter of text) {
            keyClick(letter)
        }
    }
    function test_password() {
        const { item, asked, accepted, refused } = ask(passwordType, { network: "Farol 5G", shortest: 8 })
        compare(outline(item), ["Heading: Entrar em Farol 5G", "Button: Mostrar o que está escrito", "Button: Cancelar",
            "Button: Conectar"])
        compare(reader.read(item).role, "Dialog")
        compare(reader.read(item).name, "Entrar em Farol 5G")
        compare(focused().role, "EditableText")
        compare(focused().description, "Senha da rede")
        type("curta")
        // What an assistive program reads has no letters of the password.
        verify(!focused().content.includes("curta"), focused().content)
        keyClick(Qt.Key_Return)
        compare(focused().description, "Senha da rede. Use pelo menos 8 letras ou números")
        compare(accepted.count, 0)
        type("-mas-agora-longa")
        compare(focused().description, "Senha da rede")
        click(named(item, "Mostrar o que está escrito"))
        compare(focused().role, "EditableText")
        verify(descendants(item, one => one instanceof TextInput)[0].echoMode === TextInput.Normal)
        click(named(item, "Esconder o que está escrito"))
        verify(descendants(item, one => one instanceof TextInput)[0].echoMode === TextInput.Password)
        click(named(item, "Conectar"))
        compare(accepted.signalArguments[0][0], "curta-mas-agora-longa")
        compare(descendants(item, one => one instanceof TextInput)[0].text, "")
        // The same network asks again, and the cursor is in the text whatever was used before.
        named(item, "Mostrar o que está escrito").forceActiveFocus(Qt.TabFocusReason)
        asked.wrong = true
        item.begin()
        compare(focused().description, "Senha da rede. Essa senha não funcionou. Confira e tente de novo")
        type("x")
        compare(focused().description, "Senha da rede")
        keyClick(Qt.Key_Escape)
        compare(refused.count, 1)
        item.begin()
        compare(descendants(item, one => one instanceof TextInput)[0].text, "")
        click(named(item, "Cancelar"))
        compare(refused.count, 2)
        compare(accepted.count, 1)
    }
    function test_pairing_data() {
        return [
            { tag: "compare", code: "071234", first: "É o mesmo código", others: ["Heading: Parear com Farol 5G?",
                "StaticText: Confira se o mesmo código aparece no aparelho.", "StaticText: 0 7 1   2 3 4", "Button: Cancelar", "Button: É o mesmo código"] },
            { tag: "show", code: "071234", first: "Cancelar", others: ["Heading: Parear com Farol 5G?",
                "StaticText: Digite este código no aparelho e pressione Enter nele.", "StaticText: 0 7 1   2 3 4", "Button: Cancelar"] },
            { tag: "allow", first: "Cancelar", others: ["Heading: Permitir que Farol 5G se conecte?",
                "StaticText: Permita só se o aparelho for seu e você o estiver conectando agora.", "Button: Cancelar", "Button: Permitir"] }
        ]
    }
    function test_pairing(data) {
        const { item, accepted, refused } = pairing(data.tag, { passkey: data.code ?? "" })
        compare(outline(item), data.others)
        compare(focused().name, data.first)
        if (data.first !== "Cancelar") {
            // What was on its way to another window when the question came.
            keyClick(Qt.Key_Return)
            compare(accepted.count, 0)
        }
        tryVerify(() => item.isRead)
        keyClick(Qt.Key_Return)
        compare([accepted.count, refused.count], data.first === "Cancelar" ? [0, 1] : [1, 0])
        keyClick(Qt.Key_Escape)
        compare(refused.count, data.first === "Cancelar" ? 2 : 1)
        if (data.tag === "allow") {
            click(named(item, "Permitir"))
            compare(accepted.count, 1)
        }
    }
    function test_codeOfTheDevice() {
        const { item, accepted } = pairing("write", { digits: true })
        compare(focused().name, "Código")
        keyClick(Qt.Key_Return)
        compare(focused().description, "Digite o código do aparelho")
        type("12a34567")
        compare(focused().content, "123456")
        keyClick(Qt.Key_Return)
        compare(accepted.signalArguments[0][0], "123456")
    }

    // Spec 0019: before the computer turns off, and after a change of the screen.
    function test_power_data() {
        return [
            { tag: "turn off", action: PowerActions.TurnOff, expected: ["Heading: Desligar o computador?", "Button: Cancelar", "Button: Desligar"] },
            { tag: "restart", action: PowerActions.Restart, expected: ["Heading: Reiniciar o computador?", "Button: Cancelar", "Button: Reiniciar"] },
            { tag: "blocked", action: PowerActions.TurnOff, blocks: [{ who: "Pacman", why: "Atualizando <b>pacotes</b>" }], expected: [
                "Heading: Não dá para desligar o computador agora",
                "StaticText: Espere que estes programas terminem, ou feche-os, e tente de novo.", "StaticText: Pacman",
                "StaticText: Atualizando <b>pacotes</b>", "Button: Fechar"] }
        ]
    }
    function test_power(data) {
        const { item, accepted, refused } = ask(powerType, { action: data.action, blocks: data.blocks ?? [] })
        compare(outline(item), data.expected)
        keyClick(Qt.Key_Return)
        compare([accepted.count, refused.count], data.blocks ? [0, 1] : [0, 0])
        tryVerify(() => item.isRead)
        keyClick(Qt.Key_Return)
        compare([accepted.count, refused.count], data.blocks ? [0, 2] : [1, 0])
    }
    function test_screenThatChanged() {
        const { item, asked, accepted, refused } = ask(displayType, { seconds: 15 })
        // As .dlg without an input: between the texts and the buttons there is only one space.
        waitForPolish(suite.Window.window)
        const text = descendants(item, one => one instanceof Label && one.text.startsWith("Ela volta"))[0]
        const under = named(item, "Manter").mapToItem(item, 0, 0).y - text.mapToItem(item, 0, text.height).y
        verify(Math.abs(under - Theme.dialogSpacing) <= 1, under)
        compare(outline(item), ["Heading: Manter a tela assim?", "StaticText: Ela volta ao que era em 15 segundos.", "Button: Voltar", "Button: Manter"])
        asked.seconds = 1
        compare(outline(item)[1], "StaticText: Ela volta ao que era em 1 segundo.")
        keyClick(Qt.Key_Escape)
        compare([accepted.count, refused.count], [0, 1])
    }

    // Spec 0020: discs, and programs without a window.
    function test_discs() {
        const panel = make(panelType)
        const before = outline(panel)
        services.tell(["discs", "put", "sda", "stick", "32000000000", "ORLA"])
        services.tell(["discs", "put", "sdb", "card", "8000000000", "encrypted:COFRE"])
        services.tell(["discs", "put", "sdc", "stick", "8000000000", "raw:"])
        tryVerify(() => rowsOf(panel).length === 3)
        compare(rowsOf(panel), ["ORLA; 29,8 GB; Ejetar", "Cartão de 8 GB; Protegido por senha; locked; Ejetar", "Disco de 8 GB; O Orla não conhece o formato dele; Ejetar"])
        compare(reader.read(named(panel, "ORLA")).role, "Button")
        // Nothing to open, so its row does nothing.
        compare(reader.read(named(panel, "Disco de 8 GB")).role, "StaticText")
        compare(reader.read(descendants(panel, item => item instanceof QuickRow)[0].actionButton).description, "ORLA")

        const opened = createTemporaryObject(spyType, suite, { target: Discs, signalName: "opened" })
        const stick = named(panel, "ORLA")
        stick.forceActiveFocus(Qt.TabFocusReason)
        keyClick(Qt.Key_Return)
        opened.wait()
        tryVerify(() => rowsOf(panel)[0].match(/^ORLA; .+ livres de .+; Ejetar$/), 5000, rowsOf(panel)[0])

        // The one with a password only asks for it.
        click(named(panel, "Cartão de 8 GB"))
        compare(Discs.lockedName, "Cartão de 8 GB")
        Discs.giveUp()

        const ejected = createTemporaryObject(spyType, suite, { target: Discs, signalName: "ejected" })
        services.tell(["discs", "slow", "1"])
        click(descendants(panel, item => item instanceof QuickRow)[0].actionButton)
        tryVerify(() => rowsOf(panel)[0] === "ORLA; Salvando o que falta. Ainda não remova")
        ejected.wait()
        services.tell(["discs", "slow", "0"])
        services.tell(["discs", "pull", "sdb"])
        services.tell(["discs", "pull", "sdc"])
        tryVerify(() => Discs.all.length === 0)
        compare(outline(panel), before)
    }
    function test_discQuestion() {
        const { item, asked, accepted, refused } = ask(discType, { disc: "Cartão de 8 GB", wrong: false })
        compare(outline(item), ["Heading: Abrir Cartão de 8 GB", "StaticText: Este disco é protegido. O Orla não guarda a senha dele.",
            "Button: Mostrar o que está escrito", "Button: Cancelar", "Button: Abrir"])
        keyClick(Qt.Key_Return)
        compare(focused().description, "Senha do disco. Digite a senha")
        // Any letter counts.
        type(" a ")
        keyClick(Qt.Key_Return)
        compare(accepted.signalArguments[0][0], " a ")
        asked.checking = true
        verify(outline(item).includes("Button: Conferindo…"), outline(item))
        asked.checking = false
        asked.wrong = true
        item.begin()
        compare(focused().description, "Senha do disco. Essa senha não funcionou. Confira e tente de novo")
        compare(refused.count, 0)
    }
    function test_permissionQuestion() {
        const { item, asked, accepted, refused } = ask(permissionType, { request: "Para instalar, é preciso <b>permissão</b>", program: "Loja",
            command: "/usr/bin/pacman -S orla", account: "Maria", other: "Administrador do sistema", prompt: "", news: "", wrong: false,
            writes: true, secret: true, checking: false })
        compare(outline(item), ["Heading: Permitir esta mudança?", "StaticText: Para instalar, é preciso <b>permissão</b>",
            "StaticText: Programa", "StaticText: Loja", "StaticText: Comando", "StaticText: /usr/bin/pacman -S orla", "StaticText: Conta", "StaticText: Maria",
            "Button: Mostrar o que está escrito", "Button: Usar a conta de Administrador do sistema", "Button: Cancelar", "Button: Permitir"])
        compare(focused().description, "Senha de Maria")
        type("x")
        keyClick(Qt.Key_Return)
        compare(accepted.signalArguments[0][0], "x")
        asked.wrong = true
        item.begin()
        compare(focused().description, "Senha de Maria. Essa senha não está certa. Tente de novo")
        const diverted = spyOn(asked, "diverted")
        click(named(item, "Usar a conta de Administrador do sistema"))
        compare(diverted.count, 1)
        // A code, which is not a secret.
        asked.wrong = false
        asked.prompt = "Código do celular"
        asked.secret = false
        asked.other = ""
        item.begin()
        compare(focused().name, "Código do celular")
        verify(!outline(item).includes("Button: Mostrar o que está escrito"))
        // Only a finger, so there is nothing to confirm.
        asked.writes = false
        asked.news = "Encoste o dedo no leitor"
        item.begin()
        compare(outline(item).slice(-2), ["StaticText: Encoste o dedo no leitor", "Button: Cancelar"])
        keyClick(Qt.Key_Escape)
        compare(refused.count, 1)
    }
    function test_backgroundPrograms() {
        const panel = make(panelType)
        verify(!outline(panel).includes("Button: Em segundo plano"))
        services.startBackground("usual")
        tryVerify(() => outline(panel).includes("Button: Em segundo plano"), 8000)
        const row = named(panel, "Em segundo plano")
        compare(reader.read(row).description, "Barco de teste")
        row.forceActiveFocus(Qt.TabFocusReason)
        keyClick(Qt.Key_Return)
        waitForRendering(panel)
        compare(outline(panel), ["Button: Voltar", "Heading: Em segundo plano", "Grouping: Sem janela", "Button: Barco de teste", "Button: Menu",
            "Button: Ajustes de aplicativos"])
        compare(reader.read(named(panel, "Barco de teste")).description, "Tudo em dia")
        compare(tour(panel), ["Barco de teste", "Menu", "Ajustes de aplicativos", "Voltar"])
        const used = spyOn(panel, "programUsed")
        const menu = spyOn(panel, "programMenuRequested")
        click(named(panel, "Barco de teste"))
        click(named(panel, "Menu"))
        compare([used.signalArguments[0][0], menu.signalArguments[0][0]], [BackgroundPrograms.all[0].id, BackgroundPrograms.all[0].id])
        services.tellBackground("Status NeedsAttention")
        tryVerify(() => reader.read(named(panel, "Barco de teste")).description === "Precisa de você. Tudo em dia")
        // It ends while the person looks at it.
        services.endBackground()
        tryVerify(() => outline(panel).includes("StaticText: Nenhum programa está em segundo plano agora."))
        const settings = spyOn(panel, "settingsRequested")
        click(named(panel, "Ajustes de aplicativos"))
        compare(settings.signalArguments[0][0], "apps")
        click(named(panel, "Voltar"))
        // What led there is gone too.
        compare(focused().name, "Wi-Fi")
        verify(!outline(panel).includes("Button: Em segundo plano"))
    }
    function test_menuOfAProgram() {
        services.startBackground("usual")
        tryVerify(() => BackgroundPrograms.all.length === 1, 8000)
        const lists = createTemporaryObject(listsType, suite)
        const shown = createTemporaryObject(spyType, suite, { target: BackgroundPrograms.menu, signalName: "shown" })
        BackgroundPrograms.openMenu(BackgroundPrograms.all[0].id, Qt.point(0, 0))
        shown.wait()
        const chosen = []
        const menu = () => lists.ofProgram(...shown.signalArguments[shown.count - 1], () => chosen.push("enter"), BackgroundPrograms.menu,
            line => chosen.push(line))
        let lines = menu()
        compare(lines.map(line => line.label ?? "-"), ["Abrir o barco", "-", "Sincronizar", "Velocidade", "Sair"])
        lines[3].run()
        shown.wait()
        lines = menu()
        compare(lines.map(line => line.label ?? "-"), ["Voltar", "-", "Devagar", "De_pressa"])
        compare([lines[2].checked, lines[3].checked], [false, true])
        lines[2].run()
        compare(chosen, ["enter", 41])
        lines[0].run()
        shown.wait()
        compare(menu().length, 5)
        BackgroundPrograms.menu.choose(1)
        tryVerify(() => services.backgroundHeard('event", 1, "clicked'))
        BackgroundPrograms.menu.leave()
        services.endBackground()
        tryVerify(() => BackgroundPrograms.all.length === 0)
    }

    function test_withoutSound() {
        const panel = make(panelType)
        const meter = make(meterType, { text: "Saída", value: -1 })
        services.obey("stop-sound")
        tryVerify(() => !Sound.available)
        compare(outline(panel).filter(line => line.includes("Volume") || line.includes("som")), ["StaticText: O som não está disponível",
            "Button: Opções de som"])
        verify(reader.read(named(panel, "Silenciar")).disabled)
        click(named(panel, "Opções de som"))
        compare(outline(panel), ["Button: Voltar", "Heading: Som", "StaticText: O serviço de som não está respondendo.", "Button: Ajustes de som"])
        compare(reader.read(meter).name, "Saída")
        services.obey("start-sound")
        tryVerify(() => Sound.available, 10000)
        tryVerify(() => outline(panel).includes("RadioButton: Alto-falantes (simulados)"))
    }

    function test_meter() {
        const meter = make(meterType, { symbol: "vol", text: "Alto-falantes", value: 60 })
        compare(reader.read(meter).name, "Alto-falantes, 60%")
        compare(reader.read(meter).role, "AlertMessage")
        const high = meter.height
        meter.value = -1
        compare(reader.read(meter).name, "Alto-falantes")
        compare(meter.height, high)
    }
    function test_place_data() {
        const rows = [
            { tag: "under the right end of a bar", anchor: [1391, 10, 38, 30], expected: [1056, 50, 1424, 840] },
            { tag: "under the middle", anchor: [700, 10, 38, 30], expected: [531, 50, 1424, 840] },
            { tag: "under the left end", anchor: [10, 10, 38, 30], expected: [8, 50, 1424, 840] },
            { tag: "over a bar below", anchor: [1391, 860, 38, 30], expected: [1056, 550, 1424, 840] },
            { tag: "beside a dock on the left", anchor: [20, 700, 44, 40], side: "left", inset: 90, expected: [90, 440, 1424, 876] },
            { tag: "beside a dock on the right", anchor: [1380, 700, 44, 40], side: "right", inset: 90, expected: [974, 440, 1424, 876] },
            { tag: "beside the end of a dock", anchor: [20, 870, 44, 28], side: "left", inset: 90, expected: [90, 592, 1424, 876] },
            { tag: "beside a dock at the top", anchor: [1380, 130, 44, 40], side: "right", inset: 90, expected: [974, 8, 1424, 876] }]
        return rows
    }
    function test_place(data) {
        const place = createTemporaryObject(placeType, suite, { screen: Qt.size(1440, 900), side: data.side ?? "", inset: data.inset ?? 0,
            anchor: Qt.rect(...data.anchor) })
        compare([place.x, place.y, place.maximumWidth, place.maximumHeight], data.expected)
    }

    function test_textFits_data() {
        return [85, 100, 115, 135].map(scale => ({ tag: String(scale), scale: scale }))
    }
    function test_textFits(data) {
        Appearance.textScale = data.scale
        const panel = make(panelType, { brightness: 100 })
        for (const page of ["", "sound", "wifi", "bt"]) {
            panel.page = page
            waitForRendering(panel)
            for (const label of descendants(panel, item => item instanceof Text)) {
                verify(label.width >= Math.floor(label.contentWidth), `"${label.text}" is wider than its place`)
                const place = label.mapToItem(panel, Qt.rect(0, 0, label.width, label.height))
                verify(place.x >= 0 && place.right <= panel.width + .5 && place.y >= 0 && place.bottom <= panel.height + .5,
                    `"${label.text}" is outside: ${place} in ${panel.width}x${panel.height}`)
            }
        }
    }
    // On a low monitor the panel scrolls, and what has the focus is always seen.
    function test_scrolls() {
        const panel = make(panelType, { brightness: 100, maximumHeight: 180 })
        compare(panel.height, 180)
        panel.forceActiveFocus()
        for (let i = 0; i < 8; ++i) {
            keyClick(Qt.Key_Tab)
            const item = suite.Window.activeFocusItem
            const place = item.mapToItem(panel, Qt.rect(0, 0, item.width, item.height))
            verify(place.y >= 0 && place.bottom <= panel.height + .5, `${reader.read(item).name}: ${place}`)
        }
    }
}
