// Runs inside of the prototype itself, before its own scripts: chooses the style, hides what Orla does not have yet and
// tells where the rest is. Written by make_shell_reference.py into the page.
(() => {
    const options = new URLSearchParams(location.search)
    const get = (path) => {
        const request = new XMLHttpRequest()
        request.open("GET", path, false)
        request.send()
        return JSON.parse(request.responseText)
    }
    // The same as in tests/visual/notices.json, from the newest to the oldest.
    const NOTICES = get("/tests/visual/notices.json").notices.map((one) => ({ id: one.id, app: "notices", title: one.title, body: one.body,
        at: Date.parse(one.at), read: one.read }))
    // In their own application, those of some states come from three applications.
    const SENDERS = options.get("notices") === "filters" ? ["notices", "files", "calendar", "notices"] : []
    NOTICES.forEach((one, i) => { one.app = SENDERS[i] || one.app })
    const listed = options.get("open") === "cal" || ["list", "filters"].includes(options.get("notices"))
    const style = get("/dados/estilos.json").find((one) => one.id === options.get("style"))
    localStorage.setItem("orla.v1", JSON.stringify({
        S: Object.assign({}, style.p, { theme: options.get("theme"), pins: ["browser", "terminal"], favs: ["browser", "terminal"],
            showIcons: options.get("open") === "icons", iconSize: options.get("size") || "m", wMedia: false, loginBoot: false, motion: false, restore: false }),
        desks: [{ id: "d1", name: "Área 1" }, { id: "d2", name: "Área 2" }],
        notifs: listed ? NOTICES : [],
    }))

    // Tuesday, 22 December 2026, 09:41.
    const RealDate = Date
    const now = new RealDate(2026, 11, 22, 9, 41, 0).getTime()
    window.Date = class extends RealDate {
        constructor(...values) { super(...(values.length ? values : [now])) }
        static now() { return now }
    }

    // The other pictures are of a computer without a battery, as most of the sessions of the tests.
    const powered = options.get("open") === "power"
    const hidden = [".wall", ".boot", ".dock .ib:not([title^='Visão'])",
        ".flash", ...(options.get("open") ? [".wgt"] : []),
        // Of the quick panel: the lock.
        ".panel[aria-label^=Ajustes] [aria-label=Bloquear]",
        ...(powered ? [] : ["[data-anchor=quick] svg:nth-of-type(n+3)", ".panel[aria-label^=Ajustes] [aria-label=Desligar]"])]
    const sheet = document.createElement("style")
    sheet.textContent = "*,*::before,*::after{animation:none!important;transition:none!important}"
        + (options.get("settings") || options.get("files") || options.get("notices") ? "" : ".win{visibility:hidden!important}") + hidden.join(",") + "{display:none!important}"
        + (powered ? "" : ".panel[aria-label^=Ajustes] > div:last-child > .dim{visibility:hidden!important}")
    document.addEventListener("DOMContentLoaded", () => document.body.appendChild(sheet))

    const rect = (item) => {
        const r = item.getBoundingClientRect()
        return [r.left, r.top, r.width, r.height].map((value) => Math.round(value * 100) / 100)
    }
    const visible = (selector) => [...document.querySelectorAll(selector)].filter((item) => item.offsetWidth > 0).map(rect)
    // The quick panel, one of its pages, or what a key just changed, with what Orla has in them.
    const openQuick = async (what) => {
        const O = window.Orla
        const drawn = () => new Promise((done) => setTimeout(done, 150))
        O.AUD.outs = () => [{ id: "caixas", name: "Alto-falantes (simulados)", what: "Deste computador", icon: "vol" },
            { id: "hdmi", name: "Monitor (simulado)", what: "Pelo cabo de vídeo", icon: "screen" }]
        O.AUD.ins = () => [{ id: "interno", name: "Microfone (simulado)", what: "Deste computador", icon: "mic" }]
        O.AUD.MIX.splice(0, 3, ["system", "Avisos e sistema"])
        O.set({ volume: 60, mix: { system: 80 }, micVol: 70, micMuted: false })
        // Without the search, which changes the signals by chance.
        O.NET.scan = () => {}
        const byName = (a, b) => a.name.localeCompare(b.name)
        O.NET.list.sort(byName)
        // Those that the invented services of the tests find.
        O.BTH.list.push({ id: "antigo", name: "Aparelho antigo", icon: "bt", what: "Aparelho" }, { id: "leitor", name: "Leitor", icon: "bt", what: "Aparelho" })
        O.BTH.list.sort(byName).forEach((one) => O.BTH.found.add(one.id))
        if (what === "meter") {
            // It stays until the picture is taken.
            const later = window.setTimeout
            window.setTimeout = (run, time) => time === 1500 ? 0 : later(run, time)
            O.showOsd("vol")
            return drawn()
        }
        Object.assign(O.P, { node: {}, playing: true, meta: () => ({ title: "Aria", by: "Bach" }) })
        // The panel keeps the place that its button has now.
        await document.fonts.ready
        await drawn()
        document.querySelector("[data-anchor=quick]").click()
        await drawn()
        const page = { sound: "som", wifi: "Wi-Fi", bt: "Bluetooth" }[what]
        if (page) {
            document.querySelector(`[aria-label='Opções de ${page}']`).click()
            await drawn()
        }
        if (what === "sound") {
            // Under the outputs there is an option that the prototype did not have: spec 0044.
            const last = document.querySelectorAll(".panel .qrow")[1]
            const option = last.cloneNode(true)
            const [text, note] = [...option.querySelectorAll("*")].filter((one) => one.children.length === 0 && one.textContent.trim() !== "" && !one.closest("svg"))
            text.textContent = "Volume acima de 100%"
            note.textContent = "Até 150%. O som pode distorcer"
            option.querySelector("svg").innerHTML = '<path d="M12 5v14M5 12h14"/>'
            last.after(option)
            await drawn()
        }
    }
    // The calendar with the notices, or three cards.
    const openNotices = async (what) => {
        const drawn = () => new Promise((done) => setTimeout(done, 150))
        await document.fonts.ready
        await drawn()
        if (what === "cal") {
            document.querySelector("[data-anchor=cal]").click()
        } else {
            // They stay until the picture is taken.
            const later = window.setTimeout
            window.setTimeout = (run, time) => time === 6500 ? 0 : later(run, time)
            NOTICES.slice(0, 3).reverse().forEach(({ title, body }) => window.Orla.notify({ app: "notices", title, body }))
        }
        await drawn()
    }
    // Three windows, of which only what is about them is drawn.
    const openWindows = async (what) => {
        const O = window.Orla
        const ids = what === "empty" ? [] : ["files", "notes", "clock"].map((app) => O.wm.open(app) && O.wm.active)
        if (what === "overview" || what === "empty") {
            document.querySelector("[title^='Visão']").click()
            await new Promise((done) => setTimeout(done, 150))
            return
        }
        await new Promise((done) => setTimeout(done, 150))
        const title = [...document.querySelectorAll(".win")].pop().querySelector(".wh")
        const menu = new MouseEvent("contextmenu", { bubbles: true, cancelable: true, clientX: 400, clientY: 200 })
        if (what === "layouts") {
            title.querySelector("[aria-label='Maximizar']").dispatchEvent(menu)
        } else if (what === "menu") {
            title.dispatchEvent(menu)
        } else if (what === "offer") {
            O.wm.snap(ids[0], "l")
        } else if (what === "switcher") {
            document.querySelector(".os").dispatchEvent(new KeyboardEvent("keydown", { key: "w", code: "KeyW", altKey: true, bubbles: true, cancelable: true }))
        }
    }
    // The card with the picture of the account, which only one section has.
    const measurePerson = (all, place, words) => {
        const [choices] = all(".sheet [aria-label='Imagem da conta']")
        return choices ? { person: {
            card: place(choices.parentElement.parentElement), face: place(choices.parentElement.previousElementSibling),
            name: words(choices.parentElement.querySelector("b")), note: words(choices.parentElement.querySelector(".dim")),
            choices: [...choices.children].map(place)
        } } : {}
    }
    // A section of the settings, or something in it: where each part is, from the corner of the window.
    const measureSettings = async (section, thing) => {
        const O = window.Orla
        O.wm.open("settings", { tab: section, sub: thing })
        for (let i = 0; !document.querySelector(".win .app h2"); ++i) {
            if (i > 200) {
                return { error: "The settings did not open" }
            }
            await new Promise((done) => setTimeout(done, 25))
        }
        await document.fonts.ready
        await new Promise((done) => setTimeout(done, 300))
        const win = document.querySelector(".win")
        const corner = win.getBoundingClientRect()
        const round = (value) => Math.round(value * 100) / 100
        const inside = (r) => [r.left - corner.left, r.top - corner.top, r.width, r.height].map(round)
        const place = (item) => item && inside(item.getBoundingClientRect())
        const words = (item) => {
            if (!item) {
                return null
            }
            const range = document.createRange()
            range.selectNodeContents(item)
            return inside(range.getBoundingClientRect())
        }
        const all = (selector) => [...win.querySelectorAll(selector)].filter((item) => item.offsetWidth > 0)
        const named = (selector) => Object.fromEntries(all(selector).map((item) => [item.textContent.trim(), place(item)]))
        const rows = all(".sheet .set .row").map((row) => {
            const title = row.querySelector("b")
            const control = [...row.children].filter((item) => !item.contains(title)).pop()
            return [title?.textContent.trim(), { row: place(row), title: words(title), note: words(title?.nextElementSibling), control: place(control) }]
        })
        return {
            window: place(win), side: place(win.querySelector(".side")), sheet: place(win.querySelector(".sheet")),
            search: place(win.querySelector(".find")), face: place(win.querySelector(".side .face")), account: place(win.querySelector(".side > .nav")),
            entries: named(".side .scroll .nav"), captions: named(".side .cap"),
            back: thing ? place(win.querySelector(".sheet .btn")) : null,
            title: words(win.querySelector("h2")), note: words(win.querySelector("h2 + p")),
            preview: place(win.querySelector(".sheet .mini, .sheet [style*='16 / 7']")),
            cards: all(".sheet .pick").map(place), miniatures: all(".sheet .pick .mini, .sheet .pick img").map(place),
            groups: all(".sheet .set").map(place), groupTitles: named(".sheet .cap"), rows: Object.fromEntries(rows.filter(([title]) => title)),
            swatches: all(".sheet .swatch").map(place), tiles: all(".sheet .tile").map(place), ...measurePerson(all, place, words),
        }
    }
    // A folder in the files: where each part is, from the corner of the window. The images give the picture that they show.
    const measureFiles = async (folder) => {
        const O = window.Orla
        O.set({ fview: options.get("view") || "grid" })
        O.wm.open("files", { dir: folder })
        for (let i = 0; !document.querySelector(".win .app .bar"); ++i) {
            if (i > 200) {
                return { error: "The files did not open" }
            }
            await new Promise((done) => setTimeout(done, 25))
        }
        const win = document.querySelector(".win")
        if (options.get("search")) {
            const field = win.querySelector(".find input")
            Object.getOwnPropertyDescriptor(HTMLInputElement.prototype, "value").set.call(field, options.get("search"))
            field.dispatchEvent(new Event("input", { bubbles: true }))
        }
        await document.fonts.ready
        await new Promise((done) => setTimeout(done, 300))
        if (options.get("select")) {
            const item = win.querySelectorAll("[data-node]")[Number(options.get("select"))]
            const at = item.getBoundingClientRect()
            const event = { bubbles: true, button: 0, clientX: at.x + 20, clientY: at.y + 20 }
            item.dispatchEvent(new PointerEvent("pointerdown", event))
            window.dispatchEvent(new PointerEvent("pointerup", event))
            await new Promise((done) => setTimeout(done, 300))
        }
        const corner = win.getBoundingClientRect()
        const round = (value) => Math.round(value * 100) / 100
        const inside = (r) => [r.left - corner.left, r.top - corner.top, r.width, r.height].map(round)
        const place = (item) => item && inside(item.getBoundingClientRect())
        const words = (item) => {
            if (!item) {
                return null
            }
            const range = document.createRange()
            range.selectNodeContents(item)
            return inside(range.getBoundingClientRect())
        }
        const all = (selector) => [...win.querySelectorAll(selector)].filter((item) => item.offsetWidth > 0)
        const named = (selector) => Object.fromEntries(all(selector).map((item) => [item.textContent.trim(), place(item)]))
        const address = win.querySelector(".bar > div")
        return {
            window: place(win), side: place(win.querySelector(".side")), sheet: place(win.querySelector(".sheet")),
            places: named(".side .nav"), captions: named(".side .cap, .area .cap"), used: all(".side .sx > span").map(place),
            tools: Object.fromEntries(all(".bar .ib, .bar .seg button").map((item) => [item.getAttribute("aria-label"), place(item)])),
            address: place(address), steps: [...address.querySelectorAll("button")].map((item) => [item.textContent, place(item), words(item)]),
            search: place(win.querySelector(".find")), segments: place(win.querySelector(".bar .seg")),
            trash: all(".sheet > div:nth-child(2) > .btn").map(place), area: place(win.querySelector(".area")),
            cards: all(".area .tile").map((item) => [item.textContent, place(item), place(item.querySelector(".rd")), words(item.querySelector(".cut"))]),
            titles: all(".area .fr.faint button").map((item) => [item.textContent, words(item)]),
            items: all("[data-node]").map((item) => ({ name: item.getAttribute("aria-label"), place: place(item), picture: place(item.querySelector("img")),
                text: words(item.querySelector(".nm, .cut")), facts: [...item.children].slice(1).map(words) })),
            empty: words(win.querySelector(".area .empty")), foot: place(win.querySelector(".foot")), status: all(".foot .num").map(words),
            info: place(win.querySelector("aside")), infoPicture: place(win.querySelector("aside img")), infoName: words(win.querySelector("aside b")),
            facts: all("aside > div:nth-child(3) > div").map((item) => [...item.children].map(words)), open: place(win.querySelector("aside .btn")),
        }
    }
    // The application of the notices: where each part is, from the corner of the window.
    const measureNotices = async (state) => {
        const O = window.Orla
        O.set({ dnd: state === "quiet" })
        O.wm.open("notices")
        for (let i = 0; !document.querySelector(".win .app section"); ++i) {
            if (i > 200) {
                return { error: "The notices did not open" }
            }
            await new Promise((done) => setTimeout(done, 25))
        }
        await document.fonts.ready
        await new Promise((done) => setTimeout(done, 300))
        const win = document.querySelector(".win")
        const corner = win.getBoundingClientRect()
        const inside = (r) => [r.left - corner.left, r.top - corner.top, r.width, r.height].map((value) => Math.round(value * 100) / 100)
        const place = (item) => item && inside(item.getBoundingClientRect())
        const text = (item) => {
            if (!item) {
                return null
            }
            const range = document.createRange()
            range.selectNodeContents(item)
            return inside(range.getBoundingClientRect())
        }
        const app = win.querySelector(".app")
        const sheet = app.querySelector("section")
        const buttons = [...app.querySelectorAll(".btn")]
        const rows = [...sheet.querySelectorAll(":scope > div:not(.cap):not(.empty)")]
        return {
            window: place(win), title: text(app.querySelector("b.grow")), tools: [...app.children[0].querySelectorAll(".ib")].map(place),
            filters: buttons.filter((item) => item.hasAttribute("aria-pressed")).map((item) => [item.textContent, place(item), text(item)]),
            sheet: place(sheet), captions: [...sheet.querySelectorAll(".cap")].map((item) => [item.textContent, text(item)]),
            rows: rows.map((item) => ({ place: place(item), picture: place(item.querySelector("img")), title: text(item.querySelector("b")),
                time: text(item.querySelector(".faint")), body: text(item.querySelector(".dim")), remove: place(item.lastElementChild) })),
            empty: [...sheet.querySelectorAll(".empty")].flatMap((item) => [text(item.querySelector("b")), text(item.lastChild)]),
            foot: buttons.filter((item) => !item.hasAttribute("aria-pressed")).map((item) => [item.textContent, place(item), text(item)]),
        }
    }
    const measureNotes = async (state) => {
        const O = window.Orla
        if (state === "none") {
            for (const file of Object.values(O.fs).filter((one) => one.type === "text")) {
                O.F.trash([file.id])
            }
        }
        O.wm.open("notes")
        for (let i = 0; !document.querySelector(".win .app .sheet > *"); ++i) {
            if (i > 200) {
                return { error: "The notes did not open" }
            }
            await new Promise((done) => setTimeout(done, 25))
        }
        const win = document.querySelector(".win")
        if (state === "narrow") {
            // The size of the window is its own from here on.
            Object.assign(O.wm.wins[0], { x: 200, y: 100, w: 380, h: 420 })
            O.emit()
        }
        await document.fonts.ready
        await new Promise((done) => setTimeout(done, 300))
        const app = win.querySelector(".app")
        const write = (item, text) => {
            Object.getOwnPropertyDescriptor(HTMLInputElement.prototype, "value").set.call(item, text)
            item.dispatchEvent(new Event("input", { bubbles: true }))
        }
        if (state === "find") {
            app.querySelector("[aria-label='Localizar no texto']").click()
            await new Promise((done) => setTimeout(done, 100))
            write(app.querySelector("[aria-label='Localizar']"), "de")
            await new Promise((done) => setTimeout(done, 100))
        }
        const corner = win.getBoundingClientRect()
        const inside = (r) => [r.left - corner.left, r.top - corner.top, r.width, r.height].map((value) => Math.round(value * 100) / 100)
        const isSeen = (item) => item && item.getBoundingClientRect().width > 0
        const place = (item) => isSeen(item) ? inside(item.getBoundingClientRect()) : null
        const text = (item) => {
            if (!isSeen(item)) {
                return null
            }
            const range = document.createRange()
            range.selectNodeContents(item)
            const box = range.getBoundingClientRect()
            return box.width > 0 ? [item.textContent, inside(box)] : null
        }
        const side = app.querySelector("nav")
        const sheet = app.querySelector(".sheet")
        const area = sheet.querySelector("textarea")
        const field = sheet.querySelector("[aria-label='Nome do documento']")
        const foot = sheet.querySelector(".foot")
        const strip = sheet.querySelector("[aria-label='Localizar']")?.parentElement
        return {
            window: place(win), search: place(side.querySelector(".inp")), add: place(side.querySelector(".ib")),
            files: [...side.querySelectorAll(".nav")].map((item) => ({ place: place(item), picture: place(item.querySelector("img")),
                lines: [...item.querySelectorAll(".cut")].map(text) })),
            contents: Object.values(O.fs).filter((one) => one.type === "text" && !O.F.inside(one.id, "trash")).sort((a, b) => b.mod - a.mod)
                .map((one) => [one.name, one.content || ""]),
            sheet: place(sheet), name: field && [field.value, place(field)],
            state: field && text(field.nextElementSibling),
            tools: field ? [...field.parentElement.querySelectorAll(".ib")].map(place).filter(Boolean) : [],
            area: place(area), scroll: area && area.scrollHeight, padding: area && ["paddingTop", "paddingLeft"].map((one) => parseFloat(getComputedStyle(area)[one])),
            strip: place(strip), fields: strip ? [...strip.querySelectorAll(".inp")].map(place) : [],
            hits: strip ? text(strip.querySelector("span")) : null,
            buttons: strip ? [...strip.querySelectorAll(".btn")].map((item) => [item.textContent, place(item)]) : [],
            foot: place(foot), counts: foot ? [...foot.children].map(text).filter(Boolean) : [],
            empty: [...sheet.querySelectorAll(".empty")].map((item) => [text(item.querySelector("b")), place(item.querySelector(".btn"))]),
        }
    }
    // Some keys of the calculator, by their names, and then what is on its window.
    const measureCalculator = async (state) => {
        const O = window.Orla
        const [science, history, keys, width, height] = {
            basic: [false, false, "7 Somar 8 Multiplicar 2", 340, 540], equal: [false, false, "7 Somar 8 Igual", 340, 540],
            long: [false, false, "1 Dividir 7 Somar 1 2 3 4 5 6 7 8", 340, 540], science: [true, false, "sen 3 0 ) Multiplicar 4", 340, 540],
            history: [false, true, "7 Somar 8 Igual 1 Dividir 4 Igual", 340, 540], empty: [false, true, "", 340, 540],
            small: [true, false, "5", 300, 460], wide: [true, false, "5", 700, 800],
        }[state]
        O.wm.open("calc")
        for (let i = 0; !document.querySelector(".win .app .btn"); ++i) {
            if (i > 200) {
                return { error: "The calculator did not open" }
            }
            await new Promise((done) => setTimeout(done, 25))
        }
        Object.assign(O.wm.wins[0], { x: 200, y: 60, w: width, h: height })
        O.emit()
        await document.fonts.ready
        await new Promise((done) => setTimeout(done, 300))
        const win = document.querySelector(".win")
        const app = win.querySelector(".app")
        const press = async (item) => {
            item.click()
            await new Promise((done) => setTimeout(done, 30))
        }
        if (science) {
            await press(app.querySelectorAll(".seg button")[1])
        }
        for (const name of keys.split(" ").filter(Boolean)) {
            await press([...app.querySelectorAll(".btn")].find((item) => item.getAttribute("aria-label") === name))
        }
        if (history) {
            await press(app.querySelector("[aria-label='Histórico']"))
        }
        await new Promise((done) => setTimeout(done, 300))
        const corner = win.getBoundingClientRect()
        const inside = (r) => [r.left - corner.left, r.top - corner.top, r.width, r.height].map((value) => Math.round(value * 100) / 100)
        const place = (item) => item && inside(item.getBoundingClientRect())
        const text = (item) => {
            const range = document.createRange()
            range.selectNodeContents(item)
            return [item.textContent, inside(range.getBoundingClientRect())]
        }
        const shown = app.querySelector("[title='Copiar resultado']")
        const list = app.querySelector(".scroll")
        return {
            window: place(win), modes: place(app.querySelector(".seg")), segments: [...app.querySelectorAll(".seg button")].map(place),
            history: place(app.querySelector("[aria-label='Histórico']")), shown: place(shown), texts: [...shown.children].map(text),
            size: parseFloat(getComputedStyle(shown.lastElementChild).fontSize),
            keys: [...app.querySelectorAll(".btn")].map((item) => [item.getAttribute("aria-label"), place(item), text(item)]),
            list: place(list), entries: list ? [...list.querySelectorAll(".nav")].map((item) => [place(item), ...[...item.children].map(text)]) : [],
            empty: list ? [...list.querySelectorAll(".empty b")].map(text) : [],
        }
    }
    // One page of the clock, in a moment that never moves, and then what is on its window.
    const measureClock = async (state) => {
        const O = window.Orla
        const [tab, width, height, seconds, laps] = {
            world: ["world", 580, 540], worldSmall: ["world", 360, 420], worldWide: ["world", 900, 720],
            ready: ["sw", 580, 540, 0, []], laps: ["sw", 580, 540, 83.45, [75.2, 41.03, 20.5]], longWatch: ["sw", 360, 420, 3723.05, [3700]],
            timer: ["tm", 580, 540, 300, 300], paused: ["tm", 580, 540, 90, 300], timerSmall: ["tm", 360, 420, 300, 300],
            timerWide: ["tm", 900, 720, 3600, 3600],
        }[state]
        const Real = Date
        const moment = new Real(2026, 11, 22, 9, 41, 41).getTime()
        window.Date = class extends Real {
            constructor(...given) { super(...(given.length ? given : [moment])) }
            static now() { return moment }
        }
        if (tab === "sw") {
            Object.assign(O.sw, { run: false, acc: seconds * 1000, laps: laps.map((lap) => lap * 1000) })
        } else if (tab === "tm") {
            Object.assign(O.tm, { run: false, total: laps, left: seconds * 1000 })
        }
        O.wm.open("clock", { tab })
        for (let i = 0; !document.querySelector(".win .app .seg"); ++i) {
            if (i > 200) {
                return { error: "The clock did not open" }
            }
            await new Promise((done) => setTimeout(done, 25))
        }
        Object.assign(O.wm.wins[0], { x: 200, y: 40, w: width, h: height })
        O.emit()
        await document.fonts.ready
        await new Promise((done) => setTimeout(done, 600))
        const win = document.querySelector(".win")
        const app = win.querySelector(".app")
        const corner = win.getBoundingClientRect()
        const inside = (r) => [r.left - corner.left, r.top - corner.top, r.width, r.height].map((value) => Math.round(value * 100) / 100)
        const place = (item) => item && inside(item.getBoundingClientRect())
        const text = (item) => {
            const range = document.createRange()
            range.selectNodeContents(item)
            return [item.textContent, inside(range.getBoundingClientRect())]
        }
        const sheet = app.querySelector(".sheet")
        const seg = app.querySelector(".seg")
        return {
            window: place(win), page: { world: 0, sw: 1, tm: 2 }[tab], tabs: place(seg),
            segments: [...seg.querySelectorAll("button")].map((item) => [place(item), text(item), place(item.querySelector("svg"))]),
            sheet: place(sheet), dial: place(sheet.querySelector("svg[role=img], svg[viewBox='0 0 232 232']")),
            texts: [...sheet.querySelectorAll(".num, .dim, .cap, .faint, b")].filter((item) => item.offsetWidth && !item.closest(".btn"))
                .map((item) => [...text(item), parseFloat(getComputedStyle(item).fontSize)]),
            buttons: [...sheet.querySelectorAll(".btn, .ib")].filter((item) => item.offsetWidth)
                .map((item) => [item.getAttribute("aria-label") || item.textContent, place(item), item.disabled]),
            rows: [...sheet.querySelectorAll(".fr")].map(place), list: place(sheet.querySelector(".scroll")),
        }
    }
    // The calendar on December 22, 2026, a Tuesday, with some events.
    const measureCalendar = async (state) => {
        const O = window.Orla
        const [width, height, date, week0, form] = {
            month: [900, 610, "2026-12-22", 0], longMonth: [900, 610, "2026-08-14", 0], weekFromMonday: [900, 610, "2026-12-22", 1],
            small: [420, 420, "2026-12-22", 0], wide: [1240, 800, "2026-12-22", 0],
            free: [900, 610, "2026-12-10", 0], long: [900, 610, "2026-12-09", 0], new: [900, 610, "2026-12-22", 0, "new"], edit: [900, 610, "2026-12-22", 0, "edit"],
            smallEdit: [420, 420, "2026-12-22", 0, "new"],
        }[state]
        const Real = Date
        const moment = new Real(2026, 11, 22, 9, 41, 41).getTime()
        window.Date = class extends Real {
            constructor(...given) { super(...(given.length ? given : [moment])) }
            static now() { return moment }
        }
        O.S.week0 = week0
        O.events = [["2026-12-22", "10:30", "Café com a equipe", "mare"], ["2026-12-22", "", "Aniversário da Ana", "coral"],
            ["2026-12-09", "18:15", "Um evento com um nome bem comprido, que não cabe", "ceu"],
            ["2026-12-25", "12:00", "Almoço em família", "mata"], ["2026-08-14", "", "Um", "mare"], ["2026-08-14", "08:00", "Dois", "coral"],
            // A day with more than it shows makes the whole window of the prototype grow, but not a large one.
            ...(state === "wide" ? [["2026-12-22", "15:00", "Dentista", "ameixa"], ["2026-12-22", "19:00", "Jantar", "sol"]] : [])].map(([day, time, title, color], i) => ({ id: `e${i}`, date: day, time, title, color }))
        O.wm.open("calendar", { date })
        for (let i = 0; !document.querySelector(".win .app .cday"); ++i) {
            if (i > 200) {
                return { error: "The calendar did not open" }
            }
            await new Promise((done) => setTimeout(done, 25))
        }
        Object.assign(O.wm.wins[0], { x: 150, y: 40, w: width, h: height })
        O.emit()
        const win = document.querySelector(".win")
        const app = win.querySelector(".app")
        if (form === "new") {
            app.querySelector(".btn.p").click()
        } else if (form === "edit") {
            app.querySelectorAll(".nav")[1].click()
        }
        await document.fonts.ready
        await new Promise((done) => setTimeout(done, 600))
        const corner = win.getBoundingClientRect()
        const inside = (r) => [r.left - corner.left, r.top - corner.top, r.width, r.height].map((value) => Math.round(value * 100) / 100)
        const place = (item) => item && inside(item.getBoundingClientRect())
        const text = (item) => {
            const range = document.createRange()
            range.selectNodeContents(item)
            const style = getComputedStyle(item)
            return [item.textContent, inside(range.getBoundingClientRect()), parseFloat(style.fontSize), style.fontWeight]
        }
        const [month, side] = app.querySelectorAll(".sheet")
        return {
            window: place(win), scroll: [app.clientHeight, app.scrollHeight], month: place(month), side: place(side),
            title: text(month.querySelector("b")),
            buttons: [...month.querySelectorAll(".btn, .ib")].map((item) => [item.getAttribute("aria-label") || item.textContent, place(item)]),
            head: [...month.children[1].children].map((item) => [place(item), ...text(item)]),
            days: [...month.querySelectorAll(".cday")].map((item) => ({ day: item.dataset.day, place: place(item), number: [place(item.children[0]), ...text(item.children[0])],
                items: [...item.children].slice(1).map((one) => [place(one), ...text(one)]) })),
            texts: [...side.querySelectorAll(".num, .dim, .faint, b, .nav .grow > span, p")].filter((item) => item.offsetWidth).map(text),
            items: [...side.querySelectorAll(".nav")].map((item) => [place(item), place(item.querySelector(".dot"))]),
            fields: [...side.querySelectorAll(".inp")].map(place),
            colors: [...side.querySelectorAll("[aria-pressed]")].map((item) => [item.getAttribute("aria-label"), place(item)]),
            sideButtons: [...side.querySelectorAll(".btn, .ib")].map((item) => [item.getAttribute("aria-label") || item.textContent, place(item)]),
        }
    }
    const measureGallery = async (state) => {
        const O = window.Orla
        const [width, height, album, options] = {
            grid: [920, 610, 0, {}], gridSmall: [400, 340, 0, {}], gridWide: [1240, 800, 0, {}], gridLarge: [920, 610, 0, { size: 300 }],
            gridTiny: [920, 610, 0, { size: 130 }], favorites: [920, 610, 1, {}], none: [920, 610, 1, { free: true }], noneOwn: [920, 610, 3, { free: true }],
            view: [920, 610, 0, { open: true }], viewSmall: [400, 340, 0, { open: true }], viewWide: [1240, 800, 0, { open: true }],
            viewFavorite: [920, 610, 0, { open: true, favorite: true }], viewLast: [920, 610, 0, { open: true, last: true }],
        }[state]
        if (!options.free) {
            // Two of the person: one with a long name, and one that is higher than wide.
            const canvas = Object.assign(document.createElement("canvas"), { width: 60, height: 90 })
            canvas.getContext("2d").fillStyle = "#7a5cc0"
            canvas.getContext("2d").fillRect(0, 0, 60, 90)
            O.F.create("pictures", "Uma fotografia com um nome bem comprido, que não cabe na miniatura.png", "image", { src: canvas.toDataURL(), bytes: 1 })
            O.F.create("pictures", "Praia 10.png", "image", { src: canvas.toDataURL(), bytes: 1, fav: true })
            O.F.create("pictures", "Praia 9.png", "image", { src: canvas.toDataURL(), bytes: 1 })
        }
        O.wm.open("gallery", {})
        for (let i = 0; !document.querySelector(".win .app .nav"); ++i) {
            if (i > 200) {
                return { error: "The gallery did not open" }
            }
            await new Promise((done) => setTimeout(done, 25))
        }
        Object.assign(O.wm.wins[0], { x: 100, y: 40, w: width, h: height })
        O.emit()
        const win = document.querySelector(".win")
        const app = win.querySelector(".app")
        const pause = () => new Promise((done) => setTimeout(done, 300))
        await pause()
        app.querySelectorAll(".nav")[album].click()
        if (options.size) {
            const slider = app.querySelector(".rng")
            Object.getOwnPropertyDescriptor(HTMLInputElement.prototype, "value").set.call(slider, options.size)
            slider.dispatchEvent(new Event("input", { bubbles: true }))
            slider.dispatchEvent(new Event("change", { bubbles: true }))
        }
        await pause()
        if (options.open) {
            const shots = [...app.querySelectorAll(".shot")]
            shots[options.last ? shots.length - 1 : options.favorite ? shots.findIndex((shot) => shot.textContent.startsWith("Praia 10")) : 5].click()
        }
        await document.fonts.ready
        await pause()
        await pause()
        const corner = win.getBoundingClientRect()
        const inside = (r) => [r.left - corner.left, r.top - corner.top, r.width, r.height].map((value) => Math.round(value * 100) / 100)
        const place = (item) => item && item.getClientRects().length ? inside(item.getBoundingClientRect()) : null
        const text = (item) => {
            if (!item || !item.getClientRects().length) {
                return null
            }
            const range = document.createRange()
            range.selectNodeContents(item)
            const style = getComputedStyle(item)
            return [item.textContent, inside(range.getBoundingClientRect()), parseFloat(style.fontSize), style.fontWeight, style.color]
        }
        const sheet = app.querySelector(".sheet")
        const result = { window: place(win), title: win.querySelector(".tt, .ttl, b")?.textContent, sheet: place(sheet), sheetColor: getComputedStyle(sheet).backgroundColor, bar: place(sheet.querySelector(".bar")),
            buttons: [...sheet.querySelectorAll(".bar button")].map((item) => [item.getAttribute("aria-label") || item.title || item.textContent.trim(), place(item)]) }
        if (!options.open) {
            return Object.assign(result, { side: place(app.querySelector(".side")), head: text(sheet.querySelector(".bar b")),
                albums: [...app.querySelectorAll(".nav")].map((item) => [place(item), ...[...item.querySelectorAll("span")].map(text)]),
                caption: text(app.querySelector(".cap")), slider: place(sheet.querySelector(".rng")),
                pictures: [...sheet.querySelectorAll(".shot")].map((item) => ({ place: place(item), name: text(item.querySelector(".cut")), box: place(item.querySelector(".cut")),
                    star: item.children[2] ? place(item.children[2]) : null, symbol: item.children[2] ? place(item.children[2].firstElementChild) : null })),
                empty: sheet.querySelector(".empty") ? [text(sheet.querySelector(".empty b")), (() => {
                    const range = document.createRange()
                    range.selectNode(sheet.querySelector(".empty").lastChild)
                    return [range.toString(), inside(range.getBoundingClientRect())]
                })()] : null })
        }
        const stage = sheet.children[1]
        const strip = sheet.children[2]
        return Object.assign(result, { name: text(sheet.querySelector(".bar b")), position: text(sheet.querySelector(".bar .faint")), zoom: text(sheet.querySelector(".bar .num:not(.faint)")),
            stage: place(stage), arrows: [...stage.querySelectorAll(".ib")].map(place), strip: place(strip),
            thumbnails: [...strip.querySelectorAll("button")].map((item) => [place(item), getComputedStyle(item).opacity]) })
    }
    // The media of design/Midia.dc.html in one of its states. Nothing plays here: only what the window shows is set.
    const measurePlayer = async (state) => {
        const O = window.Orla
        const [width, height, options] = {
            idle: [860, 580, {}], playing: [860, 580, { playing: true }], loading: [860, 580, { loading: true }], none: [860, 580, { none: true }],
            film: [860, 580, { film: true }], filmPlaying: [860, 580, { film: true, playing: true }], pressed: [860, 580, { pressed: true }],
            middle: [760, 520, {}], small: [400, 420, {}], wide: [1240, 800, {}], long: [860, 580, { long: true }],
        }[state]
        if (options.none) {
            Object.keys(O.fs).filter((id) => ["audio", "video"].includes(O.fs[id].type)).forEach((id) => delete O.fs[id])
        }
        if (options.long) {
            O.F.create("music", "A música com um nome tão comprido que não cabe inteira em lugar nenhum desta janela.mp3", "audio", { dur: 4205 })
        }
        O.wm.open("player", {})
        for (let i = 0; !document.querySelector(".win .app canvas"); ++i) {
            if (i > 200) {
                return { error: "The media did not open" }
            }
            await new Promise((done) => setTimeout(done, 25))
        }
        Object.assign(O.wm.wins[0], { x: 100, y: 40, w: width, h: height })
        O.emit()
        const win = document.querySelector(".win")
        const app = win.querySelector(".app")
        const pause = () => new Promise((done) => setTimeout(done, 300))
        await pause()
        const library = O.P.library()
        if (options.film) {
            O.P.load(library.find((one) => one.type === "video").id, false)
        }
        if (options.long) {
            O.P.load(library.find((one) => one.dur === 4205).id, false)
        }
        if (options.playing || options.loading) {
            O.P.playing = Boolean(options.playing)
            O.P.loading = Boolean(options.loading)
        }
        if (options.pressed) {
            O.P.shuffle = true
            O.P.repeat = true
        }
        O.emit()
        await document.fonts.ready
        await pause()
        await pause()
        const corner = win.getBoundingClientRect()
        const inside = (r) => [r.left - corner.left, r.top - corner.top, r.width, r.height].map((value) => Math.round(value * 100) / 100)
        const place = (item) => item && item.getClientRects().length ? inside(item.getBoundingClientRect()) : null
        const text = (item) => {
            if (!item || !item.getClientRects().length) {
                return null
            }
            const range = document.createRange()
            range.selectNodeContents(item)
            const style = getComputedStyle(item)
            return [item.textContent, inside(range.getBoundingClientRect()), parseFloat(style.fontSize), style.fontWeight, style.color]
        }
        const symbol = (item) => item && place(item.querySelector("svg"))
        const side = app.querySelector(".side")
        const sheet = app.querySelector(".sheet")
        const [stage, foot] = sheet.children
        const words = stage.querySelector("canvas").nextElementSibling
        return { window: place(win), side: place(side), captions: [...side.querySelectorAll(".cap")].map(text),
            tracks: [...side.querySelectorAll(".nav")].map((item) => ({ place: place(item), symbol: symbol(item), current: item.dataset.on === "true",
                name: text(item.children[1]), length: text(item.children[2]) })),
            bring: [place(side.querySelector(".btn")), symbol(side.querySelector(".btn"))],
            sheet: place(sheet), stage: place(stage), label: stage.querySelector("canvas").getAttribute("aria-label"),
            title: words && words.tagName === "DIV" && words.children.length ? words.children.length === 2 ? [text(words.children[0]), place(words.children[0])] : null : null,
            by: words && words.children.length === 2 ? text(words.children[1]) : null,
            loading: options.loading ? text(stage.lastElementChild) : null,
            big: [place(stage.querySelector("button")), symbol(stage.querySelector("button"))],
            foot: place(foot), position: text(foot.querySelectorAll(".num")[0]), length: text(foot.querySelectorAll(".num")[1]),
            sliders: [...foot.querySelectorAll(".rng")].map(place),
            buttons: [...foot.querySelectorAll("button")].map((item) => [item.getAttribute("aria-label"), place(item), symbol(item), getComputedStyle(item).color]) }
    }
    // Where each file of the desktop is, with its picture and its name.
    const words = (item) => {
        const range = document.createRange()
        range.selectNodeContents(item)
        return rect(range)
    }
    const measureIcons = () => [...document.querySelectorAll(".dico")].map((item) => ({ name: item.getAttribute("aria-label"), place: rect(item),
        picture: rect(item.querySelector("img")), text: words(item.querySelector(".lb")) }))
    const send = async (value) => fetch("/result", { method: "POST", body: JSON.stringify(value) })
    const measure = async () => {
        for (let i = 0; !document.querySelector(".dk") || !document.fonts.size; ++i) {
            if (i > 200) {
                return send({ error: "The prototype did not start" })
            }
            await new Promise((done) => setTimeout(done, 25))
        }
        // The owner of the design brought the bell into the button of the time, on 26 December 2026. design/ itself stays
        // as it was.
        const bell = document.querySelector("button.bl")
        if (bell) {
            bell.style.cssText = "height: auto; padding: 0; background: none"
            document.querySelector(".isl [data-anchor=cal]").append(bell)
        }
        // On the next day the help went from the bar into the menu of the wave, and the lock, the accounts and the power into
        // a button of their own, at the end.
        const help = [...document.querySelectorAll(".isl button")].find((button) => button.textContent === "Ajuda")
        if (help) {
            help.style.display = "none"
        }
        const overview = document.querySelector(".isl [aria-label='Visão geral das janelas'], .dst > .ib")
        const gear = overview.cloneNode(true)
        gear.classList.add("gear")
        gear.querySelector("path").setAttribute("d", window.Orla.I.gear)
        overview.parentElement.append(gear)
        if (options.get("launcher")) {
            document.querySelector("[aria-label='Menu de aplicativos'].dk").click()
        }
        if (options.get("find")) {
            await new Promise((done) => setTimeout(done, 150))
            const field = document.querySelector(".lbox .inp")
            Object.getOwnPropertyDescriptor(HTMLInputElement.prototype, "value").set.call(field, options.get("find"))
            field.dispatchEvent(new Event("input", { bubbles: true }))
        }
        if (options.get("settings")) {
            return send(await measureSettings(options.get("settings"), options.get("thing")))
        }
        if (options.get("files")) {
            return send(await measureFiles(options.get("files")))
        }
        if (options.get("calculator")) {
            return send(await measureCalculator(options.get("calculator")))
        }
        if (options.get("clock")) {
            return send(await measureClock(options.get("clock")))
        }
        if (options.get("gallery")) {
            return send(await measureGallery(options.get("gallery")))
        }
        if (options.get("player")) {
            return send(await measurePlayer(options.get("player")))
        }
        if (options.get("calendar")) {
            return send(await measureCalendar(options.get("calendar")))
        }
        if (options.get("notes")) {
            return send(await measureNotes(options.get("notes")))
        }
        if (options.get("notices")) {
            return send(await measureNotices(options.get("notices")))
        }
        if (["quick", "sound", "wifi", "bt", "meter", "power"].includes(options.get("open"))) {
            await openQuick(options.get("open"))
        } else if (["cal", "cards"].includes(options.get("open"))) {
            await openNotices(options.get("open"))
        } else if (options.get("open") && options.get("open") !== "icons") {
            await openWindows(options.get("open"))
        }
        await document.fonts.ready
        await new Promise((done) => setTimeout(done, 150))
        const L = window.Orla.L()
        return send({
            strip: visible(".strip"), islands: visible(".isl"), pages: visible(".pg"), dock: visible(".dock"),
            items: visible(".dk"), separators: visible(".dsep"), clock: visible(".dst .clk"), widget: visible(".wgt"),
            launcher: visible(".lbox"), field: visible(".lbox .inp"), applications: visible(".lapp"),
            panel: visible(".panel"), layouts: visible(".lay"), zones: visible(".lay button"), options: visible(".panel .nav"),
            panelPages: visible(".panel .pg"), offer: visible(".asst"), menu: visible(".menu"), menuItems: visible(".menu button"),
            switcher: visible(".glass[style*='46%']"), switched: visible(".glass[style*='46%'] > div"),
            windows: window.Orla.wm.wins.map((w) => ({ title: w.title, icon: w.app, height: w.z,
                area: ((r) => [r.x, r.y, r.w, r.h])(window.Orla.wm.rect(w)) })),
            desktops: visible(".ovt"), marks: visible(".ovm"), names: visible(".ovn"), add: visible(".ova"), cells: visible(".ov"),
            titles: visible(".ovl"), tools: visible(".os > .isl.glass"), tool: visible(".os > .isl.glass button"),
            texts: visible(".strip .num, .strip .dim, .strip .nm"), gears: visible("button.gear"),
            states: visible("[data-anchor=quick]"), bells: [...document.querySelectorAll("button.bl svg")].map(rect), badges: visible(".bdg, button.bl .num"),
            times: visible("[data-anchor=cal]"), cards: visible(".tn"), rows: visible(".panel .app .scroll > div:not(.cap):not(.empty)"),
            days: visible(".panel[aria-label^=Calend] button.num"), openCalendar: visible(".panel[aria-label^=Calend] .btn"), quickTiles: visible(".panel > div:first-child > .tile"),
            quickRows: visible(".panel .qrow"), sliders: visible(".panel .rng"), meter: visible(".osd"),
            area: [L.area.x, L.area.y, L.area.w, L.area.h], icons: measureIcons(), captions: visible(".lbox .cap"), found: visible(".lbox .nav"),
        })
    }
    window.addEventListener("DOMContentLoaded", () => measure().catch((error) => send({ error: String(error) })))
})()
