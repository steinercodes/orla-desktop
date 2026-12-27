// Runs inside of the lock screen of the prototype, before its own scripts: chooses the clock and what there is to show, and
// tells where everything is. Written by make_lock_reference.py into the page.
(() => {
    const options = new URLSearchParams(location.search)
    const get = (path) => {
        const request = new XMLHttpRequest()
        request.open("GET", path, false)
        request.send()
        return JSON.parse(request.responseText)
    }
    const amount = Number(options.get("notices"))
    localStorage.setItem("orla.v1", JSON.stringify({
        S: { theme: "light", motion: false, lockClock: options.get("clock"), lockNotif: "all", lockAgenda: options.has("next"),
            lockMedia: options.has("media"), lockWall: "same", lockBlur: 0, user: "Visitante Silva" },
        notifs: get("/tests/visual/notices.json").notices.slice(0, amount).map((one) => ({ id: one.id, app: "notices", title: one.title,
            body: one.body, at: Date.parse(one.at), read: false })),
    }))

    // Tuesday, 22 December 2026, 09:41.
    const RealDate = Date
    const now = new RealDate(2026, 11, 22, 9, 41, 0).getTime()
    window.Date = class extends RealDate {
        constructor(...values) { super(...(values.length ? values : [now])) }
        static now() { return now }
    }

    const boxOf = (element) => {
        const { x, y, width, height } = element.getBoundingClientRect()
        return [x, y, width, height].map((value) => Math.round(value * 100) / 100)
    }
    // The one that has the text itself.
    const withText = (place, text) => [...place.querySelectorAll("*")].filter((one) => one.textContent.trim().startsWith(text)).pop()
    const send = (value) => fetch("/result", { method: "POST", body: JSON.stringify(value) })
    const drawn = () => new Promise((done) => setTimeout(done, 200))
    const measure = async () => {
        for (let i = 0; !document.querySelector(".lk .lkf > div") || !document.fonts.size; ++i) {
            if (i > 200) {
                return send({ error: "The lock screen of the prototype did not start" })
            }
            await new Promise((done) => setTimeout(done, 25))
        }
        const O = window.Orla
        // Alone, this page does not know the size of the desktop, which decides how much there is room for.
        Object.assign(O.wm, { W: innerWidth, H: innerHeight })
        O.cred = () => "senha"
        O.dayItems = () => [{ title: "Dentista", time: "15:00" }]
        O.P = Object.assign(O.P || {}, { node: {}, playing: true, meta: () => ({ title: "Maré alta", by: "Duna" }) })
        const sheet = document.createElement("style")
        // The prototype has other people on its own, and Orla lists nobody on the lock screen.
        sheet.textContent = "*,*::before,*::after{animation:none!important;transition:none!important}"
            + (options.has("people") ? "" : ".lku{display:none!important}")
        document.body.appendChild(sheet)
        O.emit()
        if (options.has("people")) {
            const more = get("/tests/visual/people.json").map((name, i) => ({ id: `other${i}`, name: name, face: "letra", faceColor: "mare" }))
            Object.assign(O.users, { list: [O.users.list[0], ...more], guest: false })
            O.emit()
        }
        await document.fonts.ready
        await drawn()
        const lock = document.querySelector(".lk")
        const face = lock.querySelector(".lkf"), corner = [...lock.querySelectorAll(":scope > div > .lkb")]
        const measures = { date: boxOf(withText(face, "Terça-feira")), cards: [...face.querySelectorAll(".lkc")].map(boxOf),
            time: boxOf(face.querySelector(".lkh, svg[role=img]")), corner: corner.map(boxOf) }
        const more = withText(face, "e mais"), tip = withText(lock, "Clique, deslize")
        if (more) {
            measures.more = boxOf(more)
        }
        if (tip) {
            measures.tip = boxOf(tip)
        }
        if (options.has("people")) {
            measures.people = [...lock.querySelectorAll(".lku")].map((one) => [boxOf(one), boxOf(one.querySelector(".face")), boxOf(one.querySelector(".cut"))])
        }
        if (options.has("menu")) {
            corner[1].click()
            await drawn()
            measures.menu = boxOf(lock.querySelector(".lkm"))
            measures.entries = [...lock.querySelectorAll(".lkm button")].map(boxOf)
        }
        if (options.has("auth")) {
            face.parentElement.dispatchEvent(new KeyboardEvent("keydown", { key: "Enter", bubbles: true }))
            await drawn()
            const auth = lock.querySelector(".lka")
            Object.assign(measures, { smallTime: boxOf(auth.querySelector("b.num")), smallDate: boxOf(withText(auth, "Terça-feira")),
                picture: boxOf(auth.querySelector(".face")), greeting: boxOf(withText(auth, "Bom dia")), message: boxOf(auth.querySelector("[role=status]")),
                field: boxOf(auth.querySelector(".lkp")), enter: boxOf(auth.querySelector(".lkgo")), help: boxOf(withText(auth, "Esqueci")) })
        }
        return send(measures)
    }
    window.addEventListener("DOMContentLoaded", () => measure().catch((error) => send({ error: String(error) })))
})()
